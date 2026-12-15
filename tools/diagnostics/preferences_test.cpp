#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <memory>
#include <vector>
#include <string>
#include "../../srchybrid/AsyncPreferences.h"
#pragma comment(lib,"user32.lib")
static void check(bool ok){if(!ok){std::printf("FAIL error=%lu\n",GetLastError());ExitProcess(1);}}
static volatile LONG failStage=0,holdClose=0,writeMode=0;
static HANDLE entered,releaseClose,stopEntered,stopped;
static BOOL WINAPI hook(AsyncPreferences::Stage stage,const AsyncPreferences::Request&){
    if(stage==AsyncPreferences::CloseTemporary&&InterlockedCompareExchange(&holdClose,0,0)){SetEvent(entered);WaitForSingleObject(releaseClose,INFINITE);}
    if(static_cast<LONG>(stage)==InterlockedCompareExchange(&failStage,0,0)){SetLastError(ERROR_CRC);return FALSE;}return TRUE;
}
static BOOL WINAPI writer(HANDLE f,LPCVOID data,DWORD n,LPDWORD got,LPOVERLAPPED ov){
    LONG mode=InterlockedCompareExchange(&writeMode,0,0);
    if(mode==2){*got=0;return TRUE;}
    if(mode==3){SetLastError(ERROR_DISK_FULL);return FALSE;}
    if(mode==1)n=(n>1)?n/2:1;
    return WriteFile(f,data,n,got,ov);
}
static void seed(const std::wstring& path,const std::vector<BYTE>& data){
    HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,0,nullptr);check(f!=INVALID_HANDLE_VALUE);DWORD got=0;check(WriteFile(f,data.data(),static_cast<DWORD>(data.size()),&got,nullptr)&&got==data.size());check(CloseHandle(f)!=FALSE);
}
static std::vector<BYTE> read(const std::wstring& path){
    HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);check(f!=INVALID_HANDLE_VALUE);DWORD n=GetFileSize(f,nullptr);check(n!=INVALID_FILE_SIZE);std::vector<BYTE> data(n);DWORD got=0;check(ReadFile(f,data.data(),n,&got,nullptr)&&got==n);CloseHandle(f);return data;
}
static void submit(AsyncPreferences::Service& service,const std::shared_ptr<AsyncPreferences::Request>& job){DWORD e=0;check(service.Submit(job,e));job->Wait();}
static unsigned __stdcall stop(void* p){SetEvent(stopEntered);static_cast<AsyncPreferences::Service*>(p)->Stop();SetEvent(stopped);return 0;}
static LRESULT CALLBACK wnd(HWND w,UINT m,WPARAM a,LPARAM b){return DefWindowProcW(w,m,a,b);}
int wmain(int argc,wchar_t**argv){
    check(argc==2);std::wstring root=argv[1];check(CreateDirectoryW(root.c_str(),nullptr)!=FALSE);
    const std::vector<BYTE> old={'o','l','d','\r','\n'},fresh={'n','e','w','\r','\n'};
    AsyncPreferences::Service service(hook,writer);
    for(int stage=AsyncPreferences::Validate;stage<=AsyncPreferences::Replace;++stage){
        std::wstring path=root+L"\\failure-"+std::to_wstring(stage);seed(path,old);InterlockedExchange(&failStage,stage);
        auto job=std::make_shared<AsyncPreferences::Request>(path,fresh);submit(service,job);check(job->Error()==ERROR_CRC&&read(path)==old);
    }
    InterlockedExchange(&failStage,0);
    auto path=root+L"\\ordered.ini";seed(path,old);auto one=std::make_shared<AsyncPreferences::Request>(path,fresh);submit(service,one);check(!one->Error()&&read(path)==fresh&&read(path+L".bak")==old);
    auto two=std::make_shared<AsyncPreferences::Request>(path,old);submit(service,two);check(!two->Error()&&read(path)==old&&read(path+L".bak")==fresh);
    for(LONG mode=1;mode<=3;++mode){
        auto p=root+L"\\write-"+std::to_wstring(mode);seed(p,old);InterlockedExchange(&writeMode,mode);auto job=std::make_shared<AsyncPreferences::Request>(p,fresh);submit(service,job);
        check(mode==1?(!job->Error()&&read(p)==fresh):(job->Error()==static_cast<DWORD>(mode==2?ERROR_WRITE_FAULT:ERROR_DISK_FULL)&&read(p)==old));
    }
    InterlockedExchange(&writeMode,0);
    std::vector<BYTE> identity(61,1);auto identityPath=root+L"\\identity.dat";auto id=std::make_shared<AsyncPreferences::Request>(identityPath,identity,true);submit(service,id);check(!id->Error());
    auto modified=identity;modified.back()=2;InterlockedExchange(&failStage,AsyncPreferences::Replace);auto unchanged=std::make_shared<AsyncPreferences::Request>(identityPath,modified,true);submit(service,unchanged);check(!unchanged->Error()&&read(identityPath)==identity);InterlockedExchange(&failStage,0);
    modified[1]=3;auto changed=std::make_shared<AsyncPreferences::Request>(identityPath,modified,true);submit(service,changed);check(!changed->Error()&&read(identityPath)==modified&&read(identityPath+L".bak")==identity);
    auto recovering=root+L"\\recovering.dat";const std::vector<BYTE> truncated(1,0);seed(recovering,truncated);seed(recovering+L".bak",identity);
    InterlockedExchange(&failStage,AsyncPreferences::Replace);auto recoveryFailure=std::make_shared<AsyncPreferences::Request>(recovering,modified,true);submit(service,recoveryFailure);check(recoveryFailure->Error()==ERROR_CRC&&read(recovering)==truncated&&read(recovering+L".bak")==identity);
    InterlockedExchange(&failStage,0);auto recovery=std::make_shared<AsyncPreferences::Request>(recovering,modified,true);submit(service,recovery);check(!recovery->Error()&&read(recovering)==modified&&read(recovering+L".bak")==identity);
    auto dir=std::make_shared<AsyncPreferences::Request>(root+L"\\created",std::vector<BYTE>(),false,true);submit(service,dir);check(!dir->Error());auto existingDir=std::make_shared<AsyncPreferences::Request>(dir->path,std::vector<BYTE>(),false,true);submit(service,existingDir);check(!existingDir->Error());auto notDir=std::make_shared<AsyncPreferences::Request>(path,std::vector<BYTE>(),false,true);submit(service,notDir);check(notDir->Error()==ERROR_DIRECTORY);
    auto invalid=std::make_shared<AsyncPreferences::Request>(root+L"\\large",std::vector<BYTE>(AsyncPreferences::Service::MaxBytes+1));DWORD error=0;check(!service.Submit(invalid,error)&&error==ERROR_INVALID_PARAMETER);
    entered=CreateEvent(nullptr,TRUE,FALSE,nullptr);releaseClose=CreateEvent(nullptr,TRUE,FALSE,nullptr);stopEntered=CreateEvent(nullptr,TRUE,FALSE,nullptr);stopped=CreateEvent(nullptr,TRUE,FALSE,nullptr);InterlockedExchange(&holdClose,1);
    auto blocked=std::make_shared<AsyncPreferences::Request>(root+L"\\blocked",fresh);check(service.Submit(blocked,error));check(WaitForSingleObject(entered,3000)==WAIT_OBJECT_0);
    auto busy=std::make_shared<AsyncPreferences::Request>(root+L"\\busy",fresh);check(!service.Submit(busy,error)&&error==ERROR_BUSY&&!busy->Finished());
    WNDCLASSW c={};c.lpfnWndProc=wnd;c.hInstance=GetModuleHandle(nullptr);c.lpszClassName=L"PreferencesSynthetic";check(RegisterClassW(&c)!=0);HWND window=CreateWindowW(c.lpszClassName,L"",0,0,0,10,10,nullptr,nullptr,c.hInstance,nullptr);check(window!=nullptr);
    HANDLE closer=reinterpret_cast<HANDLE>(_beginthreadex(nullptr,0,stop,&service,0,nullptr));check(closer!=nullptr);check(WaitForSingleObject(stopEntered,3000)==WAIT_OBJECT_0);check(WaitForSingleObject(stopped,50)==WAIT_TIMEOUT);
    for(unsigned i=0;i<100;++i){MSG msg;check(PostMessage(window,WM_NULL,0,0)!=FALSE);while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE))DispatchMessage(&msg);}
    SetEvent(releaseClose);check(WaitForSingleObject(stopped,3000)==WAIT_OBJECT_0);blocked->Wait();check(!blocked->Error()&&read(blocked->path)==fresh);check(!service.Submit(busy,error)&&error==ERROR_SHUTDOWN_IN_PROGRESS);
    DestroyWindow(window);CloseHandle(closer);CloseHandle(entered);CloseHandle(releaseClose);CloseHandle(stopEntered);CloseHandle(stopped);
    std::puts("PASS: staged failures preserve primary; backups/order; short writes; identity; bounded admission; GUI pump during blocked close; Stop drains active write.");return 0;
}
