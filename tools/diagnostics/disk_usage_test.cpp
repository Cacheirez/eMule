// SPDX-License-Identifier: GPL-2.0-or-later
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <stdexcept>
#include "../../srchybrid/AsyncDiskUsage.h"
#define CHECK(x) do{if(!(x))throw std::runtime_error(#x);}while(0)
static HANDLE entered,released;static volatile LONG calls=0,fail=0;
static DWORD WINAPI SlowClose(LPCWSTR path,ULONGLONG& size){
    ::InterlockedIncrement(&calls);if(::InterlockedCompareExchange(&fail,0,0))return ERROR_CRC;
    size=path[0]==L'a'?123:456;::SetEvent(entered);
    if(::WaitForSingleObject(released,10000)!=WAIT_OBJECT_0)return ERROR_TIMEOUT;
    return 0;
}
static void Wait(const std::shared_ptr<AsyncDiskUsage::Request>& r){const DWORD start=::GetTickCount();while(!r->Finished()&&::GetTickCount()-start<5000)::Sleep(1);CHECK(r->Finished());}
static DWORD WINAPI StopService(void* p){static_cast<AsyncDiskUsage::Service*>(p)->Stop();return 0;}
int wmain(int argc,wchar_t** argv){
 try{
    CHECK(argc==2);entered=::CreateEvent(nullptr,TRUE,FALSE,nullptr);released=::CreateEvent(nullptr,TRUE,FALSE,nullptr);CHECK(entered&&released);
    {
        AsyncDiskUsage::Service service(SlowClose);AsyncDiskUsage::Snapshot view;ULONGLONG size=999;DWORD error=0;
        CHECK(!view.Get(service,L"a",100,size,error));CHECK(::WaitForSingleObject(entered,5000)==WAIT_OBJECT_0);
        const DWORD start=::GetTickCount();for(unsigned i=0;i<10000;++i)CHECK(!view.Get(service,L"a",101,size,error));
        CHECK(::GetTickCount()-start<1000&&calls==1&&size==999);
        // Rename/cancel while a close is blocked: old result must never appear.
        CHECK(!view.Get(service,L"b",102,size,error));::SetEvent(released);
        bool known=false;for(unsigned i=0;i<5000&&!known;++i){known=view.Get(service,L"b",103,size,error);::Sleep(1);}CHECK(known&&size==456);
        // Expiry/error is unknown, not zero or a stale success. Retry is bounded.
        ::InterlockedExchange(&fail,1);CHECK(!view.Get(service,L"b",30103,size,error));
        DWORD observed=0;for(unsigned i=0;i<5000&&!observed;++i){CHECK(!view.Get(service,L"b",30104,size,error));observed=error;::Sleep(1);}CHECK(observed==ERROR_CRC);
        const LONG before=calls;for(unsigned i=0;i<10000;++i)CHECK(!view.Get(service,L"b",30105,size,error));CHECK(calls==before);
        ::InterlockedExchange(&fail,0);CHECK(!view.Get(service,L"b",60104,size,error));
        known=false;for(unsigned i=0;i<5000&&!known;++i){known=view.Get(service,L"b",60105,size,error);::Sleep(1);}CHECK(known&&size==456);
    }
    {
        ::ResetEvent(entered);::ResetEvent(released);AsyncDiskUsage::Service service(SlowClose);
        std::shared_ptr<AsyncDiskUsage::Request> jobs[32],extra;DWORD error=0;
        CHECK(service.Submit(L"a",jobs[0],error));CHECK(::WaitForSingleObject(entered,5000)==WAIT_OBJECT_0);
        for(unsigned i=1;i<32;++i)CHECK(service.Submit(L"a",jobs[i],error));
        CHECK(!service.Submit(L"a",extra,error)&&error==ERROR_BUSY&&!extra);
        for(unsigned i=1;i<32;++i)jobs[i]->Cancel();
        HANDLE stop=::CreateThread(nullptr,0,StopService,&service,0,nullptr);CHECK(stop);
        CHECK(::WaitForSingleObject(stop,30)==WAIT_TIMEOUT);::SetEvent(released);
        CHECK(::WaitForSingleObject(stop,5000)==WAIT_OBJECT_0);::CloseHandle(stop);
        CHECK(jobs[0]->Finished());for(unsigned i=1;i<32;++i)CHECK(jobs[i]->Finished()&&jobs[i]->Error()==ERROR_OPERATION_ABORTED);
        CHECK(!service.Submit(L"a",extra,error)&&error==ERROR_SHUTDOWN_IN_PROGRESS);
    }
    {
        HANDLE f=::CreateFileW(argv[1],GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);CHECK(f!=INVALID_HANDLE_VALUE);
        DWORD bytes=0;CHECK(::DeviceIoControl(f,FSCTL_SET_SPARSE,nullptr,0,nullptr,0,&bytes,nullptr));
        LARGE_INTEGER end;end.QuadPart=8*1024*1024;CHECK(::SetFilePointerEx(f,end,nullptr,FILE_BEGIN)&&::SetEndOfFile(f));::CloseHandle(f);
        AsyncDiskUsage::Service service;std::shared_ptr<AsyncDiskUsage::Request> r;DWORD error=0;
        CHECK(service.Submit(argv[1],r,error));Wait(r);CHECK(!r->Error()&&r->Bytes()<8*1024*1024);r.reset();
        CHECK(::DeleteFileW(argv[1]));CHECK(service.Submit(argv[1],r,error));Wait(r);CHECK(r->Error()==ERROR_FILE_NOT_FOUND);
    }
    CHECK(AsyncDiskUsage::RequiredSpace(1000,0,true,500,40)==0);
    CHECK(AsyncDiskUsage::RequiredSpace(1000,1000,true,500,40)==1000);
    CHECK(AsyncDiskUsage::RequiredSpace(1000,0,false,500,40)==540);
    CHECK(AsyncDiskUsage::RequiredSpace(1000,0,false,990,100)==110);
    CHECK(AsyncDiskUsage::RequiredSpace(1000,0,false,1,1000)==1000);
    ::CloseHandle(entered);::CloseHandle(released);
    std::puts("PASS disk usage: blocked close, 10000 GUI reads, rename/cancel, errors/retry, capacity32, safe Stop, sparse physical size, conservative planning");return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}
}
