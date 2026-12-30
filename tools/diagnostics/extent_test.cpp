// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../srchybrid/AsyncFileSync.h"
#include <winioctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
static HANDLE entered,released;
static volatile LONG failure,worker;
static void check(bool value,const char* label){printf("%s %s\n",value?"PASS":"FAIL",label);fflush(stdout);if(!value)exit(1);}
static BOOL WINAPI controlled(HANDLE h,LPCWSTR path,const FileExtent::Plan& plan,FileExtent::Result& result){
    ::InterlockedExchange(&worker,static_cast<LONG>(::GetCurrentThreadId()));::SetEvent(entered);
    if(::WaitForSingleObject(released,10000)!=WAIT_OBJECT_0){::SetLastError(ERROR_TIMEOUT);return FALSE;}
    if(failure){::SetLastError(static_cast<DWORD>(failure));return FALSE;}
    return FileExtent::Apply(h,path,plan,result);
}
static void finished(const std::shared_ptr<AsyncFileSync::Request>& r){
    DWORD start=::GetTickCount();while(!r->Finished()&&::GetTickCount()-start<10000)::Sleep(1);
    check(r->Finished(),"bounded-test-deadline");
}
static ULONGLONG length(HANDLE h){LARGE_INTEGER size={};check(::GetFileSizeEx(h,&size)!=FALSE,"observe-size");return static_cast<ULONGLONG>(size.QuadPart);}
static void resize(HANDLE h,LONGLONG n){LARGE_INTEGER p;p.QuadPart=n;check(::SetFilePointerEx(h,p,nullptr,FILE_BEGIN)&&::SetEndOfFile(h),"external-fixture-resize");}
static unsigned __stdcall unblock(void*){::Sleep(100);::SetEvent(released);return 0;}
int wmain(int argc,wchar_t**argv){
    if(argc!=2)return 2;
    const std::wstring path=argv[1],other=path+L".other",renamed=path+L".renamed";
    ::DeleteFileW(path.c_str());::DeleteFileW(other.c_str());::DeleteFileW(renamed.c_str());
    HANDLE owner=::CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    check(owner!=INVALID_HANDLE_VALUE,"ordinary-pinned-owner");
    std::vector<BYTE> prefix(16384,0x5a);DWORD bytes=0;
    check(::WriteFile(owner,prefix.data(),static_cast<DWORD>(prefix.size()),&bytes,nullptr)&&bytes==prefix.size(),"seed-original-bytes");
    LARGE_INTEGER pos;pos.QuadPart=123;check(::SetFilePointerEx(owner,pos,nullptr,FILE_BEGIN)!=FALSE,"seed-owner-position");
    entered=::CreateEvent(nullptr,TRUE,FALSE,nullptr);released=::CreateEvent(nullptr,TRUE,FALSE,nullptr);check(entered&&released,"test-gates");
    FileExtent::State state;check(!state.Covers(0,false)&&state.Needed(65536)==65536,"unknown-size-is-conservative");state.Seed(prefix.size());
    AsyncFileSync::Service service(::FlushFileBuffers,FileGrowth::GrowOnly,controlled);
    FileExtent::Plan grow={65536,131072,prefix.size(),false};DWORD error=0;
    std::shared_ptr<AsyncFileSync::Request> request;
    check(service.SubmitExtent(owner,path.c_str(),grow,request,error),"submit-without-waiting-for-size-io");
    check(::WaitForSingleObject(entered,10000)==WAIT_OBJECT_0&&!request->Finished()&&static_cast<DWORD>(worker)!=::GetCurrentThreadId(),"slow-size-query-is-off-producer");
    check(state.Covers(16383,false)&&!state.Covers(16384,false)&&state.Needed(65536)==49152,"unconfirmed-growth-does-not-admit-data");
    HANDLE io=::CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
    check(io!=INVALID_HANDLE_VALUE,"independent-overlapped-handle");HANDLE port=::CreateIoCompletionPort(io,nullptr,7,1);check(port!=nullptr,"real-iocp-port");
    OVERLAPPED ov={};ov.Offset=2048;BYTE update[128];memset(update,0xa5,sizeof update);
    BOOL ok=::WriteFile(io,update,sizeof update,nullptr,&ov);check(ok||::GetLastError()==ERROR_IO_PENDING,"old-prefix-can-write-during-grow-only-query");
    ::SetEvent(released);ULONG_PTR key=0;OVERLAPPED*completed=nullptr;
    check(::GetQueuedCompletionStatus(port,&bytes,&key,&completed,10000)&&key==7&&completed==&ov&&bytes==sizeof update,"prefix-write-retires-independently");
    finished(request);check(!request->Error()&&request->ExtentResult().length==65536,"worker-confirms-actual-extended-size");
    state.Accept(grow,request->ExtentResult());check(state.Covers(65535,false)&&!state.Covers(65536,false),"only-confirmed-prefix-admitted");
    LARGE_INTEGER zero={},current={};check(::SetFilePointerEx(owner,zero,&current,FILE_CURRENT)&&current.QuadPart==123,"size-worker-preserves-owner-file-pointer");
    resize(owner,131328);FileExtent::Plan observe={0,65536,65536,false};FileExtent::Result result={};
    check(FileExtent::Apply(owner,path.c_str(),observe,result)&&result.length==131328&&length(owner)==131328,"oversize-observation-does-not-truncate-with-writes-admitted");
    state.Accept(observe,result);check(state.NeedsTrim()&&!state.Covers(0,false),"oversize-stops-all-new-admissions");
    request.reset();::ResetEvent(entered);::ResetEvent(released);FileExtent::Plan trim={0,65536,65536,true};
    check(service.SubmitExtent(owner,path.c_str(),trim,request,error),"quiescent-exclusive-validation-submitted");
    check(::WaitForSingleObject(entered,10000)==WAIT_OBJECT_0&&!state.Covers(0,true)&&length(owner)==131328,"exclusive-fence-retained-while-trim-is-pending");
    ::SetEvent(released);finished(request);check(!request->Error()&&request->ExtentResult().length==65536&&length(owner)==65536,"quiescent-worker-trims-only-tail");
    state.Accept(trim,request->ExtentResult());check(!state.NeedsTrim()&&state.Covers(65535,false),"trim-result-reopens-admission");
    LARGE_INTEGER start={};check(::SetFilePointerEx(owner,start,nullptr,FILE_BEGIN)!=FALSE,"seek-prefix-after-tail-trim");
    std::vector<BYTE> trimmed(65536);check(::ReadFile(owner,trimmed.data(),static_cast<DWORD>(trimmed.size()),&bytes,nullptr)&&bytes==trimmed.size(),"read-after-tail-trim");
    bool trimIntact=true;for(size_t i=0;i<trimmed.size();++i){BYTE expected=i>=2048&&i<2176?0xa5:i<prefix.size()?0x5a:0;if(trimmed[i]!=expected){trimIntact=false;break;}}
    check(trimIntact,"tail-trim-preserves-entire-valid-prefix-and-concurrent-write");
    resize(owner,8192);FileExtent::Plan lost={65536,131072,65536,true};
    check(!FileExtent::Apply(owner,path.c_str(),lost,result)&&::GetLastError()==ERROR_FILE_INVALID&&length(owner)==8192,"unexpected-shrink-is-error-not-zero-regrowth");
    state.Fail();check(!state.Covers(0,false)&&state.Needed(131072)==131072,"failure-quarantines-cache-without-forgetting-old-floor");
    check(state.Length()==65536,"confirmed-floor-retained-for-recovery-validation");resize(owner,65536);
    HANDLE different=::CreateFileW(other.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    check(different!=INVALID_HANDLE_VALUE,"identity-fixture");
    check(!FileExtent::Apply(owner,other.c_str(),grow,result)&&::GetLastError()==ERROR_FILE_INVALID&&length(different)==0,"identity-mismatch-cannot-grow-or-trim-other-file");::CloseHandle(different);
    request.reset();::InterlockedExchange(&failure,ERROR_DISK_FULL);
    check(service.SubmitExtent(owner,path.c_str(),grow,request,error),"submit-injected-disk-full");finished(request);
    check(request->Error()==ERROR_DISK_FULL&&length(owner)==65536,"disk-full-preserved-not-published-as-confirmed-growth");
    request.reset();::InterlockedExchange(&failure,0);FileExtent::Plan full={131072,131072,65536,true};
    check(service.SubmitExtent(owner,path.c_str(),full,request,error),"explicit-retry-full-allocation");finished(request);
    check(!request->Error()&&length(owner)==131072,"full-allocation-has-exact-size-without-extra-byte-sentinel");state.Accept(full,request->ExtentResult());
    ::ResetEvent(entered);::ResetEvent(released);request.reset();std::vector<std::shared_ptr<AsyncFileSync::Request>> jobs;
    for(unsigned i=0;i<AsyncFileSync::Service::Capacity;++i){std::shared_ptr<AsyncFileSync::Request> r;check(service.SubmitExtent(owner,path.c_str(),full,r,error),"bounded-queue-admit");jobs.push_back(r);}
    check(::WaitForSingleObject(entered,10000)==WAIT_OBJECT_0,"bounded-worker-held");
    check(!service.SubmitExtent(owner,path.c_str(),full,request,error)&&error==ERROR_BUSY&&!request,"full-queue-defers-without-changing-owner-state");
    ::SetEvent(released);finished(jobs.back());check(service.SubmitExtent(owner,path.c_str(),full,request,error),"deferred-query-retried");finished(request);
    DWORD returned=0;BOOL sparse=::DeviceIoControl(owner,FSCTL_SET_SPARSE,nullptr,0,nullptr,0,&returned,nullptr);
    if(sparse){
        FileExtent::Plan sparseGrow={262144,262144,131072,true};
        check(FileExtent::Apply(owner,path.c_str(),sparseGrow,result)&&result.length==262144,"sparse-file-confirmed-zero-extension");
        check(FileExtent::Apply(owner,path.c_str(),full,result)&&result.length==131072,"sparse-file-quiescent-tail-trim");
    }
    else puts("SKIP sparse fixture unavailable on this filesystem");
    request.reset();::ResetEvent(entered);::ResetEvent(released);
    check(service.SubmitExtent(owner,path.c_str(),full,request,error),"accepted-before-shutdown");check(::WaitForSingleObject(entered,10000)==WAIT_OBJECT_0,"shutdown-query-held");
    ::CloseHandle(io);::CloseHandle(port);::CloseHandle(owner);
    check(!::MoveFileW(path.c_str(),renamed.c_str())&&::GetLastError()==ERROR_SHARING_VIOLATION,"pending-size-operation-pins-path-for-cancel-and-complete");
    HANDLE helper=reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,unblock,nullptr,0,nullptr));check(helper!=nullptr,"shutdown-release-helper");
    check(service.Stop()==ERROR_DISK_FULL,"shutdown-drains-and-retains-errors");::WaitForSingleObject(helper,INFINITE);::CloseHandle(helper);
    check(request->Finished()&&!request->Error()&&::MoveFileW(path.c_str(),renamed.c_str()),"handles-released-before-finished-and-rename");
    owner=::CreateFileW(renamed.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);check(owner!=INVALID_HANDLE_VALUE,"reopen-final-file");
    std::vector<BYTE> contents(131072);check(::ReadFile(owner,contents.data(),static_cast<DWORD>(contents.size()),&bytes,nullptr)&&bytes==contents.size(),"read-final-bytes");
    bool intact=true;for(size_t i=0;i<contents.size();++i){BYTE expected=i>=2048&&i<2176?0xa5:i<8192?0x5a:0;if(contents[i]!=expected){intact=false;break;}}
    check(intact,"prefix-and-concurrent-write-intact-through-trim-error-retry-and-drain");
    ::CloseHandle(owner);::CloseHandle(entered);::CloseHandle(released);::DeleteFileW(renamed.c_str());::DeleteFileW(other.c_str());
    puts("PASS asynchronous extent validation, admission bounds, quiescent trim, errors and shutdown; synthetic files only");return 0;
}
