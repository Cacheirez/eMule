// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../srchybrid/BoundedWritePump.h"
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>

static void check(bool result, const char* name) {
    printf("%s %s\n", result ? "PASS" : "FAIL", name); fflush(stdout);
    if (!result) exit(1);
}
const DWORD Chunk = 1024;
enum Mode { Write, ImmediateError, ShortPacket, ReadPipe };
struct Job {
    OVERLAPPED ov;
    HANDLE file;
    Mode mode;
    std::vector<BYTE> data;
    Job(HANDLE handle, unsigned id, Mode kind) : ov(), file(handle), mode(kind),
        data(Chunk, static_cast<BYTE>((id*17+3)&255)) { ov.Offset = id*Chunk; }
};
struct Fixture {
    HANDLE port, started, done, capped, release, idle, submitted;
    CRITICAL_SECTION lock;
    volatile LONG accepting, stop, wake, completed, succeeded, failed, peak, error;
    bool hold, silent, cancelPipe, cancelled;
    unsigned collects;
    std::deque<std::unique_ptr<Job>> incoming, local;
    std::map<OVERLAPPED*,std::unique_ptr<Job>> pending;
    Fixture(bool gate=false, bool noWake=false) : accepting(1), stop(0), wake(0),
        completed(0), succeeded(0), failed(0), peak(0), error(0), hold(gate), silent(noWake),
        cancelPipe(false), cancelled(false), collects(0) {
        ::InitializeCriticalSection(&lock);
        port=::CreateIoCompletionPort(INVALID_HANDLE_VALUE,nullptr,0,1);
        started=::CreateEvent(nullptr,TRUE,FALSE,nullptr); done=::CreateEvent(nullptr,TRUE,FALSE,nullptr);
        capped=::CreateEvent(nullptr,TRUE,FALSE,nullptr); release=::CreateEvent(nullptr,TRUE,FALSE,nullptr);
        idle=::CreateEvent(nullptr,TRUE,FALSE,nullptr); submitted=::CreateEvent(nullptr,TRUE,FALSE,nullptr);
        check(port && started && done && capped && release && idle && submitted,"fixture-resources");
    }
    ~Fixture() {
        check(pending.empty() && local.empty() && incoming.empty(),"no-owned-requests-abandoned");
        ::CloseHandle(port); ::CloseHandle(started); ::CloseHandle(done); ::CloseHandle(capped);
        ::CloseHandle(release); ::CloseHandle(idle); ::CloseHandle(submitted); ::DeleteCriticalSection(&lock);
    }
    void Attach(HANDLE file) { check(::CreateIoCompletionPort(file,port,1,0)==port,"associate-real-iocp-handle"); }
    void Notify() {
        if (!silent && ::InterlockedCompareExchange(&wake,1,0)==0)
            check(::PostQueuedCompletionStatus(port,0,BoundedWritePump::WakeKey,nullptr)!=FALSE,"post-coalesced-wake");
    }
    bool Add(HANDLE file,unsigned id,Mode mode=Write) {
        std::unique_ptr<Job> job(new Job(file,id,mode));
        ::EnterCriticalSection(&lock);
        const bool ok=accepting!=0;
        if(ok) incoming.push_back(std::move(job));
        ::LeaveCriticalSection(&lock);
        if(ok) Notify();
        return ok;
    }
    void Stop() {
        ::EnterCriticalSection(&lock); ::InterlockedExchange(&accepting,0); ::LeaveCriticalSection(&lock);
        ::InterlockedExchange(&stop,1); Notify();
    }
    void Collect() {
        ::EnterCriticalSection(&lock);
        while(!incoming.empty() && local.size()<BoundedWritePump::Capacity) {
            local.push_back(std::move(incoming.front())); incoming.pop_front();
        }
        ++collects;
        if(collects>=2 && incoming.empty() && local.empty() && pending.empty()) ::SetEvent(idle);
        ::LeaveCriticalSection(&lock);
        if(cancelPipe && StopRequested() && !cancelled && !pending.empty()) {
            cancelled=true;
            check(::CancelIo(pending.begin()->second->file)!=FALSE,"cancel-from-issuing-thread");
        }
    }
    bool Queued() const { return !local.empty(); }
    unsigned Pending() const { return static_cast<unsigned>(pending.size()); }
    bool StopRequested() { return ::InterlockedCompareExchange(&stop,0,0)!=0; }
    void WakeConsumed() { ::InterlockedExchange(&wake,0); }
    void RecordFailure(DWORD code) {
        ::InterlockedCompareExchange(&error,static_cast<LONG>(code),0);
        ::InterlockedIncrement(&failed); ::InterlockedIncrement(&completed);
    }
    void SubmitOne() {
        std::unique_ptr<Job> job=std::move(local.front()); local.pop_front();
        if(job->mode==ImmediateError) { RecordFailure(ERROR_DISK_FULL); return; }
        Job* raw=job.get(); OVERLAPPED* ov=&raw->ov;
        pending.emplace(ov,std::move(job)); // owns memory before issuing real I/O
        DWORD fault=0;
        if(raw->mode==ShortPacket)
            check(::PostQueuedCompletionStatus(port,1,1,ov)!=FALSE,"synthetic-short-completion-packet");
        else {
            const BOOL ok=raw->mode==ReadPipe
                ? ::ReadFile(raw->file,raw->data.data(),Chunk,nullptr,ov)
                : ::WriteFile(raw->file,raw->data.data(),Chunk,nullptr,ov);
            if(!ok) fault=::GetLastError();
        }
        if(fault && fault!=ERROR_IO_PENDING) { pending.erase(ov); RecordFailure(fault); return; }
        const LONG count=static_cast<LONG>(pending.size());
        if(count>peak) ::InterlockedExchange(&peak,count);
        if(count>static_cast<LONG>(BoundedWritePump::Capacity)) check(false,"kernel-depth-never-exceeds-cap");
        ::SetEvent(submitted);
        if(hold && count==static_cast<LONG>(BoundedWritePump::Capacity)) {
            hold=false; ::SetEvent(capped);
            check(::WaitForSingleObject(release,10000)==WAIT_OBJECT_0,"release-controlled-full-batch");
        }
    }
    void Complete(DWORD bytes,ULONG_PTR key,OVERLAPPED* ov,DWORD fault) {
        if(key!=1 || pending.find(ov)==pending.end()) check(false,"completion-retired-exactly-once");
        const DWORD result=BoundedWritePump::CompletionError(bytes,Chunk,fault);
        pending.erase(ov); // kernel completion is the only normal lifetime release
        if(result) RecordFailure(result);
        else { ::InterlockedIncrement(&succeeded); ::InterlockedIncrement(&completed); }
    }
    static unsigned __stdcall Thread(void* context) {
        Fixture* self=static_cast<Fixture*>(context); ::SetEvent(self->started);
        const DWORD result=BoundedWritePump::Run(self->port,*self);
        if(result) check(false,"unexpected-port-failure");
        ::SetEvent(self->done); return 0;
    }
    HANDLE Start() {
        HANDLE thread=reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,Thread,this,0,nullptr));
        check(thread!=nullptr,"start-native-pump-thread"); return thread;
    }
    void Join(HANDLE thread) {
        check(::WaitForSingleObject(done,10000)==WAIT_OBJECT_0,"pump-drains-within-test-deadline");
        ::WaitForSingleObject(thread,INFINITE); ::CloseHandle(thread);
    }
};
struct Files {
    HANDLE handles[2]; std::wstring names[2];
    Files(const std::wstring& base,DWORD size) {
        for(unsigned i=0;i<2;++i) {
            names[i]=base+(i?L".other":L".first"); ::DeleteFileW(names[i].c_str());
            HANDLE owner=::CreateFileW(names[i].c_str(),GENERIC_READ|GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            check(owner!=INVALID_HANDLE_VALUE,"create-synthetic-file");
            LARGE_INTEGER target; target.QuadPart=size;
            check(::SetFilePointerEx(owner,target,nullptr,FILE_BEGIN) && ::SetEndOfFile(owner),"size-synthetic-file");
            ::CloseHandle(owner);
            handles[i]=::CreateFileW(names[i].c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
            check(handles[i]!=INVALID_HANDLE_VALUE,"open-overlapped-file");
        }
    }
    ~Files() { for(unsigned i=0;i<2;++i) { ::CloseHandle(handles[i]); ::DeleteFileW(names[i].c_str()); } }
    void Verify(unsigned jobs,unsigned failures) {
        for(unsigned file=0;file<2;++file) {
            HANDLE read=::CreateFileW(names[file].c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            std::vector<BYTE> actual(jobs*Chunk),expected(jobs*Chunk,0); DWORD bytes=0;
            check(read!=INVALID_HANDLE_VALUE && ::ReadFile(read,actual.data(),static_cast<DWORD>(actual.size()),&bytes,nullptr)
                && bytes==actual.size(),"read-synthetic-contents"); ::CloseHandle(read);
            for(unsigned id=failures;id<jobs;++id) if((id&1)==file)
                for(unsigned j=0;j<Chunk;++j) expected[id*Chunk+j]=static_cast<BYTE>((id*17+3)&255);
            check(actual==expected,"out-of-order-multiple-file-content-exact");
        }
    }
};
struct EmptyBackend {
    void Collect() {} bool Queued() {return false;} unsigned Pending() {return 0;}
    bool StopRequested() {return false;} void SubmitOne() {} void WakeConsumed() {}
    void Complete(DWORD,ULONG_PTR,OVERLAPPED*,DWORD) {}
};
int wmain(int argc,wchar_t** argv) {
    if(argc!=2) return 2;
    const std::wstring base=argv[1];
    {
        const unsigned jobs=1101;
        Files files(base,jobs*Chunk); Fixture f(true);
        f.Attach(files.handles[0]); f.Attach(files.handles[1]);
        for(unsigned i=0;i<jobs;++i)
            if(!f.Add(files.handles[i&1],i,i<70?ImmediateError:i==70?ShortPacket:Write)) check(false,"burst-admission");
        HANDLE thread=f.Start();
        check(::WaitForSingleObject(f.capped,10000)==WAIT_OBJECT_0,"burst-reaches-but-does-not-exceed-32");
        f.Stop();
        check(!f.Add(files.handles[0],jobs),"admission-fence-rejects-new-work");
        check(::WaitForSingleObject(f.done,50)==WAIT_TIMEOUT,"shutdown-does-not-free-held-pending-requests");
        ::SetEvent(f.release); f.Join(thread);
        check(f.peak==32 && f.completed==static_cast<LONG>(jobs) && f.succeeded==1030 && f.failed==71,
            "all-1101-admitted-jobs-retire-with-errors-accounted-and-depth-32");
        check(f.error==ERROR_DISK_FULL,"immediate-disk-full-preserved");
        files.Verify(jobs,71);
    }
    {
        const unsigned jobs=274;
        Files files(base+L".late",jobs*Chunk); Fixture f(false,true);
        f.Attach(files.handles[0]); f.Attach(files.handles[1]); HANDLE thread=f.Start();
        check(::WaitForSingleObject(f.idle,10000)==WAIT_OBJECT_0,"pump-waits-with-no-work");
        for(unsigned i=0;i<17;++i) f.Add(files.handles[i&1],i);
        const DWORD start=::GetTickCount();
        while(f.completed<17 && ::GetTickCount()-start<10000) ::Sleep(1);
        check(f.completed==17,"late-partial-batch-progresses-even-without-wake-post");
        for(unsigned i=17;i<jobs;++i) f.Add(files.handles[i&1],i);
        f.Stop(); f.Join(thread);
        check(f.completed==static_cast<LONG>(jobs) && !f.failed && f.peak<=32,"late-producer-and-close-drain-all-work");
        files.Verify(jobs,0);
    }
    {
        std::wstring name=L"\\\\.\\pipe\\emule-bounded-test-"+std::to_wstring(::GetCurrentProcessId());
        HANDLE server=::CreateNamedPipeW(name.c_str(),PIPE_ACCESS_INBOUND|FILE_FLAG_OVERLAPPED,
            PIPE_TYPE_BYTE|PIPE_WAIT,1,4096,4096,0,nullptr);
        check(server!=INVALID_HANDLE_VALUE,"create-controlled-pipe");
        OVERLAPPED connect={}; connect.hEvent=::CreateEvent(nullptr,TRUE,FALSE,nullptr);
        const BOOL connected=::ConnectNamedPipe(server,&connect);
        check(connected || ::GetLastError()==ERROR_IO_PENDING,"begin-pipe-connection");
        HANDLE client=::CreateFileW(name.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
        DWORD bytes=0;
        check(client!=INVALID_HANDLE_VALUE && ::GetOverlappedResult(server,&connect,&bytes,TRUE),"complete-pipe-connection");
        ::CloseHandle(connect.hEvent);
        {
            Fixture f; f.cancelPipe=true; f.Attach(server); f.Add(server,0,ReadPipe); HANDLE thread=f.Start();
            check(::WaitForSingleObject(f.submitted,10000)==WAIT_OBJECT_0,"real-pending-pipe-io");
            f.Stop(); f.Join(thread);
            check(f.failed==1 && f.error==ERROR_OPERATION_ABORTED && f.completed==1,
                "false-gqcs-with-overlapped-retires-exact-cancellation-error");
        }
        ::CloseHandle(client); ::CloseHandle(server);
    }
    EmptyBackend empty;
    check(BoundedWritePump::Run(INVALID_HANDLE_VALUE,empty)==ERROR_INVALID_HANDLE,"port-error-without-overlapped-is-not-a-completion");
    check(BoundedWritePump::CompletionError(1,Chunk,0)==ERROR_WRITE_FAULT,
        "short-completion-cannot-be-marked-written");
    puts("PASS bounded IOCP scheduling, errors, late arrival and shutdown; synthetic data only");
    return 0;
}
