// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../srchybrid/AsyncPartMetadata.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace AsyncPartMetadata;
static HANDLE entered,released;
static volatile LONG blocked,failStage;
static void check(bool result,const char* name){printf("%s %s\n",result?"PASS":"FAIL",name);fflush(stdout);if(!result)exit(1);}
static BOOL WINAPI controlled(Stage stage,const Request&) {
    if(stage==Validate && ::InterlockedCompareExchange(&blocked,0,1)==1) {
        ::SetEvent(entered);
        if(::WaitForSingleObject(released,10000)!=WAIT_OBJECT_0){::SetLastError(ERROR_TIMEOUT);return FALSE;}
    }
    if(static_cast<LONG>(stage)==failStage){::SetLastError(ERROR_DISK_FULL);return FALSE;}
    return TRUE;
}
static void finished(const std::shared_ptr<Request>& r) {
    DWORD start=::GetTickCount();while(!r->Finished()&&::GetTickCount()-start<10000)::Sleep(1);
    check(r->Finished(),"metadata-worker-finishes-within-test-deadline");
}
static std::vector<BYTE> record(BYTE marker) {
    std::vector<BYTE> bytes(257,marker);bytes[0]=0xe0;
    for(unsigned i=1;i<5;++i)bytes[i]=0;return bytes;
}
static std::vector<BYTE> expected(std::vector<BYTE> bytes,const std::shared_ptr<Request>& r) {
    for(unsigned i=0;i<4;++i)bytes[1+i]=static_cast<BYTE>(r->PersistedDate()>>(i*8));return bytes;
}
static std::vector<BYTE> read(const std::wstring& path) {
    HANDLE f=::CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
    check(f!=INVALID_HANDLE_VALUE,"open-synthetic-metadata");LARGE_INTEGER size={};
    check(::GetFileSizeEx(f,&size)&&size.QuadPart>=0&&size.QuadPart<1024*1024,"synthetic-size-bounded");
    std::vector<BYTE> bytes(static_cast<size_t>(size.QuadPart));DWORD done=0;
    check(::ReadFile(f,bytes.data(),static_cast<DWORD>(bytes.size()),&done,nullptr)&&done==bytes.size(),"read-synthetic-metadata");
    ::CloseHandle(f);return bytes;
}
static void clean(const std::wstring& base) {
    for(const wchar_t* suffix:{L".part",L".part.met",L".part.met.bak",L".part.met.backup",L".part.met.bak.backup",L".renamed"})
        ::DeleteFileW((base+suffix).c_str());
}
static HANDLE dataFile(const std::wstring& path) {
    HANDLE h=::CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    check(h!=INVALID_HANDLE_VALUE,"create-synthetic-data-file");BYTE data[4096];memset(data,0x5a,sizeof data);DWORD done=0;
    check(::WriteFile(h,data,sizeof data,&done,nullptr)&&done==sizeof data,"synthetic-data-content");
    return h;
}
static std::shared_ptr<Request> snapshot(HANDLE data,const std::wstring& base,const std::vector<BYTE>& bytes,bool preserve=false) {
    DWORD error=0;auto r=Service::Snapshot(data,(base+L".part").c_str(),(base+L".part.met").c_str(),
        bytes.data(),bytes.size(),true,preserve,error);
    check(r&&error==0,"create-owned-snapshot");return r;
}
static void submit(Service& service,const std::shared_ptr<Request>& r) {
    DWORD start=::GetTickCount(),error=0;
    while(!service.Submit(r,error)&&error==ERROR_BUSY&&::GetTickCount()-start<10000)::Sleep(1);
    check(error==0,"snapshot-admitted");
}
static unsigned __stdcall unblock(void*){::Sleep(100);::SetEvent(released);return 0;}
int wmain(int argc,wchar_t** argv) {
    if(argc!=2)return 2;
    const std::wstring base=argv[1];clean(base);
    HANDLE data=dataFile(base+L".part");
    entered=::CreateEvent(nullptr,TRUE,FALSE,nullptr);released=::CreateEvent(nullptr,TRUE,FALSE,nullptr);
    check(entered&&released,"test-gates");
    {
        Service service(DefaultDate,controlled);auto a=record(0x11);auto r=snapshot(data,base,a);
        blocked=1;submit(service,r);
        check(::WaitForSingleObject(entered,10000)==WAIT_OBJECT_0&&!r->Finished(),"producer-returns-while-metadata-worker-blocked");
        DWORD error=0;check(!service.Submit(r,error)&&error==ERROR_BUSY,"same-snapshot-cannot-be-enqueued-twice");
        a[25]=0xee;::SetEvent(released);finished(r);
        check(r->Error()==0&&r->PrimaryCommitted(),"initial-primary-and-backup-persist-before-ready");
        check(read(base+L".part.met")==expected(record(0x11),r)&&read(base+L".part.met.bak")==expected(record(0x11),r),
            "immutable-snapshot-bytes-and-date-identical-in-primary-and-backup");
        check(::InterlockedCompareExchange64(&g_bytes,0,0)==0,"finished-owner-does-not-pin-payload-budget");

        for(Stage stage:{OpenTemporary,WriteTemporary,CommitTemporary,ReplacePrimary,OpenBackup,WriteBackup,CommitBackup,ReplaceBackup}) {
            auto beforePrimary=read(base+L".part.met"),beforeBackup=read(base+L".part.met.bak");
            auto bytes=record(static_cast<BYTE>(0x20+stage));auto failed=snapshot(data,base,bytes);
            failStage=stage;submit(service,failed);finished(failed);failStage=0;
            check(failed->Error()==ERROR_DISK_FULL&&failed->CurrentStage()==stage,"stage-failure-and-error-preserved");
            check(read(base+L".part.met.bak")==beforeBackup,"failed-transaction-preserves-previous-backup");
            if(stage<=ReplacePrimary)check(!failed->PrimaryCommitted()&&read(base+L".part.met")==beforePrimary,"pre-publication-failure-keeps-old-primary");
            else check(failed->PrimaryCommitted()&&read(base+L".part.met")==expected(bytes,failed),"backup-failure-keeps-valid-new-primary");
        }
        // A later explicit retry remains valid after failures.
        auto b=snapshot(data,base,record(0x42));auto c=snapshot(data,base,record(0x53));
        submit(service,b);submit(service,c);finished(c);
        check(b->Finished()&&!b->Error()&&!c->Error()&&read(base+L".part.met")==expected(record(0x53),c),"fifo-generations-cannot-publish-old-state-over-new");
        auto backup=read(base+L".part.met.bak");auto d=snapshot(data,base,record(0x64),true);
        submit(service,d);finished(d);
        check(!d->Error()&&read(base+L".part.met")==expected(record(0x64),d)&&read(base+L".part.met.bak")==backup,"preserve-existing-recovery-backup-flag");
        check(service.Stop()==ERROR_DISK_FULL,"shutdown-retains-first-error-and-drains-accepted-work");
        auto late=snapshot(data,base,record(0x75));
        check(!service.Submit(late,error)&&error==ERROR_SHUTDOWN_IN_PROGRESS,"no-acceptance-after-shutdown");
    }
    check(::InterlockedCompareExchange64(&g_bytes,0,0)==0,"budget-released-after-requests-destroyed");
    {
        Service service(DefaultDate,controlled);std::vector<std::shared_ptr<Request>> jobs;
        ::ResetEvent(entered);::ResetEvent(released);blocked=1;
        for(unsigned i=0;i<Service::Capacity;++i){auto r=snapshot(data,base,record(static_cast<BYTE>(i)));submit(service,r);jobs.push_back(r);}
        check(::WaitForSingleObject(entered,10000)==WAIT_OBJECT_0,"bounded-worker-held");
        auto deferred=snapshot(data,base,record(0x99));DWORD error=0;
        check(!service.Submit(deferred,error)&&error==ERROR_BUSY,"capacity-includes-active-request-and-defers-without-loss");
        ::SetEvent(released);finished(jobs.back());submit(service,deferred);finished(deferred);
        check(!deferred->Error()&&read(base+L".part.met.bak")==expected(record(0x99),deferred),"deferred-snapshot-progresses-and-backup-matches-last-generation");
        check(service.Stop()==0,"bounded-queue-drains");
    }
    {
        std::vector<BYTE> large(33*1024*1024,0);large[0]=0xe0;DWORD error=0;
        auto a=Service::Snapshot(data,(base+L".part").c_str(),(base+L".part.met").c_str(),large.data(),large.size(),true,false,error);
        auto b=Service::Snapshot(data,(base+L".part").c_str(),(base+L".part.met").c_str(),large.data(),large.size(),true,false,error);
        check(a&&!b&&error==ERROR_BUSY,"unsubmitted-snapshots-share-bounded-global-budget");a.reset();
        check(::InterlockedCompareExchange64(&g_bytes,0,0)==0,"unsubmitted-budget-released");
    }
    {
        Service service(DefaultDate,controlled);::ResetEvent(entered);::ResetEvent(released);blocked=1;
        auto r=snapshot(data,base,record(0xa6));submit(service,r);
        check(::WaitForSingleObject(entered,10000)==WAIT_OBJECT_0,"request-active-before-owner-close");
        ::CloseHandle(data);data=INVALID_HANDLE_VALUE;
        check(!::MoveFileW((base+L".part").c_str(),(base+L".renamed").c_str())&&::GetLastError()==ERROR_SHARING_VIOLATION,"active-request-pins-file-until-cancel-or-complete-can-proceed");
        HANDLE helper=reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,unblock,nullptr,0,nullptr));check(helper!=nullptr,"shutdown-release-helper");
        check(service.Stop()==0,"shutdown-waits-for-accepted-snapshot");::WaitForSingleObject(helper,INFINITE);::CloseHandle(helper);
        check(r->Finished()&&!r->Error()&&::MoveFileW((base+L".part").c_str(),(base+L".renamed").c_str()),"handles-released-before-finished-and-rename");
    }
    ::CloseHandle(entered);::CloseHandle(released);clean(base);
    check(::InterlockedCompareExchange64(&g_bytes,0,0)==0,"all-snapshot-budget-returned");
    puts("PASS asynchronous metadata transactions, recovery copies, errors, budget and shutdown; synthetic files only");return 0;
}
