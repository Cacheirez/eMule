// SPDX-License-Identifier: GPL-2.0-or-later
// One disk reader, bounded FIFO; only owned bytes/results cross the boundary.
#pragma once
#include <windows.h>
#include <process.h>
#include <memory>
#include <vector>
#include <new>
#include <string>
#include "DownloadIoDiagnostics.h"
namespace AsyncPartHash {
class Service;
class Request {
public:
    Request(ULONGLONG offset, DWORD bytes) : offset(offset), bytes(bytes), pinned(INVALID_HANDLE_VALUE), done(0), cancelled(0), error(ERROR_IO_PENDING) {}
    virtual ~Request(){if(pinned!=INVALID_HANDLE_VALUE)::CloseHandle(pinned);}
    bool Finished() const{return ::InterlockedCompareExchange(&done,0,0)!=0;}
    DWORD Error() const{return Finished()?error:ERROR_IO_PENDING;}
    void Cancel(){::InterlockedExchange(&cancelled,1);}
    bool Cancelled() const{return ::InterlockedCompareExchange(&cancelled,0,0)!=0;}
    void Wait() const{while(!Finished())::Sleep(10);} // destruction/shutdown only
    const ULONGLONG offset;
    const DWORD bytes;
protected:
    virtual DWORD Calculate(const BYTE* data,DWORD size)=0;
private:
    friend class Service;
    Request(const Request&)=delete;Request&operator=(const Request&)=delete;
    HANDLE pinned;
    std::wstring path;
    mutable volatile LONG done,cancelled;
    DWORD error;
};
class Service {
public:
    typedef BOOL(WINAPI* ReadFunction)(HANDLE,LPVOID,DWORD,LPDWORD,LPOVERLAPPED);
    static const unsigned Capacity=32;
    static const DWORD MaxBytes=16*1024*1024; // only the active reader allocates bytes
    explicit Service(ReadFunction read=::ReadFile):wake(nullptr),thread(nullptr),head(0),count(0),outstanding(0),stopping(false),initError(0),reader(read){
        ready=::InitializeCriticalSectionAndSpinCount(&lock,0)!=FALSE;
        if(!ready){initError=ERROR_NOT_ENOUGH_MEMORY;return;}
        wake=::CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!wake)initError=::GetLastError();
    }
    ~Service(){Stop();if(thread)::CloseHandle(thread);if(wake)::CloseHandle(wake);if(ready)::DeleteCriticalSection(&lock);}
    bool Submit(HANDLE file,LPCWSTR path,const std::shared_ptr<Request>& job,DWORD& error){
        error=0;if(initError){error=initError;return false;}
        if(!path||!*path||!job||!job->bytes||job->bytes>MaxBytes||job->offset>0x7fffffffffffffffULL-job->bytes||job->pinned!=INVALID_HANDLE_VALUE||job->Finished()){
            error=ERROR_INVALID_PARAMETER;return false;
        }
        Guard guard(lock);if(stopping){error=ERROR_SHUTDOWN_IN_PROGRESS;return false;}
        if(outstanding==Capacity){error=ERROR_BUSY;return false;}
        try{job->path=path;}catch(const std::bad_alloc&){error=ERROR_NOT_ENOUGH_MEMORY;return false;}
        if(!::DuplicateHandle(::GetCurrentProcess(),file,::GetCurrentProcess(),&job->pinned,0,FALSE,DUPLICATE_SAME_ACCESS)){error=::GetLastError();return false;}
        if(!thread){thread=reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,Entry,this,0,nullptr));if(!thread){::CloseHandle(job->pinned);job->pinned=INVALID_HANDLE_VALUE;error=ERROR_NOT_ENOUGH_MEMORY;return false;}}
        jobs[(head+count)%Capacity]=job;++count;++outstanding;::SetEvent(wake);return true;
    }
    void Stop(){if(!ready)return;HANDLE join;{Guard guard(lock);stopping=true;join=thread;if(wake)::SetEvent(wake);}if(join)::WaitForSingleObject(join,INFINITE);}
private:
    struct Guard{CRITICAL_SECTION& cs;explicit Guard(CRITICAL_SECTION& c):cs(c){::EnterCriticalSection(&cs);}~Guard(){::LeaveCriticalSection(&cs);}};
    Service(const Service&)=delete;Service&operator=(const Service&)=delete;
    static unsigned __stdcall Entry(void* p){::SetThreadPriority(::GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);return static_cast<Service*>(p)->Run();}
    DWORD Execute(Request& job){
        if(job.Cancelled())return ERROR_OPERATION_ABORTED;
        // The duplicate pins identity; the named reader has its own file position.
        // All open/query/seek/read I/O stays on this worker, including identity validation.
        DownloadIoDiagnostics::Scope diagnostic(DownloadIoDiagnostics::HashRead,&job);
        HANDLE file=::CreateFileW(job.path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(file==INVALID_HANDLE_VALUE)return ::GetLastError();
        DWORD error=0;BY_HANDLE_FILE_INFORMATION before={},opened={};LARGE_INTEGER size={},position={};
        if(!::GetFileInformationByHandle(job.pinned,&before)||!::GetFileInformationByHandle(file,&opened))error=::GetLastError();
        else if((!before.nFileIndexLow&&!before.nFileIndexHigh)||before.dwVolumeSerialNumber!=opened.dwVolumeSerialNumber||before.nFileIndexLow!=opened.nFileIndexLow||before.nFileIndexHigh!=opened.nFileIndexHigh)error=ERROR_FILE_INVALID;
        else if(!::GetFileSizeEx(file,&size))error=::GetLastError();
        else if(size.QuadPart<0||static_cast<ULONGLONG>(size.QuadPart)<job.offset+job.bytes)error=ERROR_HANDLE_EOF;
        if(!error){position.QuadPart=static_cast<LONGLONG>(job.offset);if(!::SetFilePointerEx(file,position,nullptr,FILE_BEGIN))error=::GetLastError();}
        try{
            std::vector<BYTE> data;if(!error)data.resize(job.bytes);
            DWORD offset=0;
            while(!error&&offset<job.bytes){
                if(job.Cancelled()){error=ERROR_OPERATION_ABORTED;break;}
                DWORD got=0,n=(job.bytes-offset>8192)?8192:job.bytes-offset;
                if(!reader(file,data.data()+offset,n,&got,nullptr)){error=::GetLastError();if(!error)error=ERROR_READ_FAULT;}
                else if(got!=n)error=ERROR_HANDLE_EOF;
                else offset+=got;
            }
            if(!error&&!::GetFileSizeEx(file,&size))error=::GetLastError();
            if(!error&&(size.QuadPart<0||static_cast<ULONGLONG>(size.QuadPart)<job.offset+job.bytes))error=ERROR_HANDLE_EOF;
            if(!error)error=job.Cancelled()?ERROR_OPERATION_ABORTED:job.Calculate(data.data(),job.bytes);
            if(job.Cancelled())error=ERROR_OPERATION_ABORTED;
        }catch(const std::bad_alloc&){error=ERROR_NOT_ENOUGH_MEMORY;}catch(...){error=ERROR_UNHANDLED_EXCEPTION;}
        if(!::CloseHandle(file)&&!error)error=::GetLastError();return error;
    }
    unsigned Run(){for(;;){::WaitForSingleObject(wake,INFINITE);for(;;){
        std::shared_ptr<Request> job;
        {Guard guard(lock);if(!count){if(stopping)return 0;break;}job.swap(jobs[head]);head=(head+1)%Capacity;--count;}
        DWORD error=Execute(*job);::CloseHandle(job->pinned);job->pinned=INVALID_HANDLE_VALUE;job->error=error;
        ::InterlockedExchange(&job->done,1);{Guard guard(lock);--outstanding;}
    }}}
    CRITICAL_SECTION lock;HANDLE wake,thread;bool ready;unsigned head,count,outstanding;bool stopping;DWORD initError;ReadFunction reader;
    std::shared_ptr<Request> jobs[Capacity];
};
}
