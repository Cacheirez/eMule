#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#pragma comment(lib,"user32.lib")
#include <vector>
#include <memory>
#include "../../srchybrid/AsyncPartHash.h"
static void check(bool ok){if(!ok){std::printf("FAIL %lu\n",GetLastError());ExitProcess(1);}}
struct Job:AsyncPartHash::Request{
    explicit Job(ULONGLONG at=0,DWORD size=65536):Request(at,size),sum(0),calls(0){}
    unsigned sum,calls;
    DWORD Calculate(const BYTE* data,DWORD n) override{++calls;for(DWORD i=0;i<n;++i)sum+=data[i];return 0;}
};
static HANDLE entered,releaseRead;static volatile LONG mode=0;
static BOOL WINAPI readTest(HANDLE f,LPVOID b,DWORD n,LPDWORD got,LPOVERLAPPED ov){
    LONG m=InterlockedCompareExchange(&mode,0,0);
    if(m==1){SetEvent(entered);WaitForSingleObject(releaseRead,INFINITE);}
    if(m==2){*got=n-1;return TRUE;}
    if(m==3){SetLastError(ERROR_CRC);return FALSE;}
    return ReadFile(f,b,n,got,ov);
}
static LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM a,LPARAM b){return DefWindowProc(w,m,a,b);}
int wmain(int argc,wchar_t**argv){
    check(argc==2);HANDLE f=CreateFileW(argv[1],GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_NEW,0,nullptr);check(f!=INVALID_HANDLE_VALUE);
    std::vector<BYTE> bytes(131072,7);DWORD written=0;check(WriteFile(f,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)&&written==bytes.size());
    LARGE_INTEGER at;at.QuadPart=123;check(SetFilePointerEx(f,at,nullptr,FILE_BEGIN)!=FALSE);
    entered=CreateEvent(nullptr,TRUE,FALSE,nullptr);releaseRead=CreateEvent(nullptr,TRUE,FALSE,nullptr);
    AsyncPartHash::Service service(readTest);DWORD error=0;
    auto valid=std::make_shared<Job>();check(service.Submit(f,argv[1],valid,error));valid->Wait();check(!valid->Error()&&valid->calls==1&&valid->sum==65536*7);
    LARGE_INTEGER zero={},position={};check(SetFilePointerEx(f,zero,&position,FILE_CURRENT)&&position.QuadPart==123); // independent file position
    auto eof=std::make_shared<Job>(131071,2);check(service.Submit(f,argv[1],eof,error));eof->Wait();check(eof->Error()==ERROR_HANDLE_EOF&&!eof->calls);
    std::wstring other=std::wstring(argv[1])+L".other";
    HANDLE second=CreateFileW(other.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_NEW,0,nullptr);check(second!=INVALID_HANDLE_VALUE);
    check(WriteFile(second,bytes.data(),1,&written,nullptr)&&written==1);
    auto wrongFile=std::make_shared<Job>(0,1);check(service.Submit(second,argv[1],wrongFile,error));wrongFile->Wait();check(wrongFile->Error()==ERROR_FILE_INVALID&&!wrongFile->calls);CloseHandle(second);
    InterlockedExchange(&mode,2);auto shortRead=std::make_shared<Job>();check(service.Submit(f,argv[1],shortRead,error));shortRead->Wait();check(shortRead->Error()==ERROR_HANDLE_EOF&&!shortRead->calls);
    InterlockedExchange(&mode,3);auto failed=std::make_shared<Job>();check(service.Submit(f,argv[1],failed,error));failed->Wait();check(failed->Error()==ERROR_CRC&&!failed->calls);
    InterlockedExchange(&mode,1);auto blocked=std::make_shared<Job>();check(service.Submit(f,argv[1],blocked,error));check(WaitForSingleObject(entered,3000)==WAIT_OBJECT_0);
    std::vector<std::shared_ptr<Job>> queued;
    for(unsigned i=1;i<AsyncPartHash::Service::Capacity;++i){auto q=std::make_shared<Job>();check(service.Submit(f,argv[1],q,error));queued.push_back(q);}
    auto rejected=std::make_shared<Job>();check(!service.Submit(f,argv[1],rejected,error)&&error==ERROR_BUSY&&!rejected->Finished());
    WNDCLASSW cls={};cls.lpfnWndProc=wnd;cls.hInstance=GetModuleHandle(nullptr);cls.lpszClassName=L"PartHashSynthetic";check(RegisterClassW(&cls)!=0);
    HWND window=CreateWindowW(cls.lpszClassName,L"",0,0,0,10,10,nullptr,nullptr,cls.hInstance,nullptr);check(window!=nullptr);
    for(unsigned i=0;i<100;++i){MSG msg;check(PostMessage(window,WM_NULL,0,0)!=FALSE);while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE))DispatchMessage(&msg);}
    blocked->Cancel();for(auto& q:queued)q->Cancel();SetEvent(releaseRead);blocked->Wait();check(blocked->Error()==ERROR_OPERATION_ABORTED&&!blocked->calls);
    for(auto& q:queued){q->Wait();check(q->Error()==ERROR_OPERATION_ABORTED&&!q->calls);}
    service.Stop();check(!service.Submit(f,argv[1],rejected,error)&&error==ERROR_SHUTDOWN_IN_PROGRESS);
    DestroyWindow(window);CloseHandle(entered);CloseHandle(releaseRead);CloseHandle(f);
    std::puts("PASS: owned range/position, EOF/short/error, 32-job cap, GUI pump while read blocked, cancellation and safe drain.");return 0;
}
