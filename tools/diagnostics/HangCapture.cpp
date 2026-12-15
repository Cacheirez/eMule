// SPDX-License-Identifier: GPL-2.0-or-later
// External, opt-in watcher. Never attaches to or terminates an existing eMule.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <process.h>
#include <processsnapshot.h>
#include <dbghelp.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <psapi.h>
#include <algorithm>
#include <string>
#include <vector>
#include <sstream>
#include <stdexcept>
#include <stdint.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <cwctype>
#include <cstring>
#include <stdio.h>
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"dbghelp.lib")
#pragma comment(lib,"psapi.lib")
namespace {
const uint64_t MiB=1024ULL*1024,FileLimit=768*MiB,RootLimit=4096*MiB,Reserve=2048*MiB;
const char* ClientHash="04f70b3999c245d5bb6c660800e1644b5c3a069b6e2409ea8756cdf7160ff4e4";
struct Handle {HANDLE h;explicit Handle(HANDLE value=nullptr):h(value){}~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)::CloseHandle(h);}Handle(const Handle&)=delete;Handle&operator=(const Handle&)=delete;};
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::wstring full(const std::wstring& p){wchar_t b[32768];DWORD n=::GetFullPathNameW(p.c_str(),32768,b,nullptr);require(n&&n<32768,"Invalid absolute path");return b;}
std::wstring parent(const std::wstring&p){return p.substr(0,p.find_last_of(L"\\/"));}
std::wstring self(){wchar_t b[32768];DWORD n=::GetModuleFileNameW(nullptr,b,32768);require(n&&n<32768,"Module path");return b;}
std::wstring quote(const std::wstring&s){require(s.find(L'"')==std::wstring::npos,"Invalid path quote");return L"\""+s+L"\"";}
std::string utf8(const std::wstring&s){int n=::WideCharToMultiByte(CP_UTF8,0,s.c_str(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);std::string r(static_cast<size_t>(n),'\0');if(n)::WideCharToMultiByte(CP_UTF8,0,s.c_str(),static_cast<int>(s.size()),&r[0],n,nullptr,nullptr);return r;}
std::string json(const std::wstring&s){std::string r="\"";for(char c:utf8(s)){if(c=='\\'||c=='"'){r+='\\';r+=c;}else if(static_cast<unsigned char>(c)<32)r+='?';else r+=c;}return r+'"';}
std::string utc(){SYSTEMTIME s;::GetSystemTime(&s);char b[64];sprintf_s(b,"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",s.wYear,s.wMonth,s.wDay,s.wHour,s.wMinute,s.wSecond,s.wMilliseconds);return b;}
uint64_t tick(){LARGE_INTEGER t;::QueryPerformanceCounter(&t);return static_cast<uint64_t>(t.QuadPart);}
uint64_t stamp(HANDLE h){FILETIME c,e,k,u;require(::GetProcessTimes(h,&c,&e,&k,&u)!=FALSE,"Process identity");return (static_cast<uint64_t>(c.dwHighDateTime)<<32)|c.dwLowDateTime;}
bool alive(HANDLE h){return ::WaitForSingleObject(h,0)==WAIT_TIMEOUT;}
void writeAll(HANDLE h,const void*p,size_t n){const BYTE*b=static_cast<const BYTE*>(p);while(n){DWORD done=0,part=static_cast<DWORD>(std::min(n,static_cast<size_t>(1024*1024)));require(::WriteFile(h,b,part,&done,nullptr)&&done&&done<=part,"Write output");b+=done;n-=done;}}
void smallFile(const std::wstring&p,const std::string&s){Handle h(::CreateFileW(p.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));require(h.h!=INVALID_HANDLE_VALUE,"Create private result");writeAll(h.h,s.data(),s.size());}
bool exists(const std::wstring&p){return ::GetFileAttributesW(p.c_str())!=INVALID_FILE_ATTRIBUTES;}
void cleanPath(const std::wstring&p){
    std::wstring a=full(p);require(a.size()>3&&towupper(a[0])==L'C'&&a[1]==L':',"Output must stay on C: NVMe");
    for(size_t n=3;n<=a.size();++n)if(n==a.size()||a[n]==L'\\'){
        std::wstring q=a.substr(0,n);DWORD attr=::GetFileAttributesW(q.c_str());
        if(attr!=INVALID_FILE_ATTRIBUTES)require(!(attr&FILE_ATTRIBUTE_REPARSE_POINT),"Reparse output path rejected");
    }
    require(::GetDriveTypeW(L"C:\\")==DRIVE_FIXED,"C: must be a fixed local drive");
}
void mkdir(const std::wstring&p){cleanPath(p);if(!::CreateDirectoryW(p.c_str(),nullptr))require(::GetLastError()==ERROR_ALREADY_EXISTS,"Create output directory");cleanPath(p);}
uint64_t treeBytes(const std::wstring&p,unsigned depth=0){
    require(depth<8,"Output directory depth");WIN32_FIND_DATAW f;HANDLE h=::FindFirstFileW((p+L"\\*").c_str(),&f);if(h==INVALID_HANDLE_VALUE)return 0;
    uint64_t bytes=0;unsigned count=0;
    do {if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;
        if(++count>10000||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){::FindClose(h);throw std::runtime_error("Output tree rejected");}
        bytes+=(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)?treeBytes(p+L"\\"+f.cFileName,depth+1):((static_cast<uint64_t>(f.nFileSizeHigh)<<32)|f.nFileSizeLow);
    }while(::FindNextFileW(h,&f));::FindClose(h);return bytes;
}
uint64_t freeBytes(const std::wstring&p){ULARGE_INTEGER a,b,c;require(::GetDiskFreeSpaceExW(p.c_str(),&a,&b,&c)!=FALSE,"Query NVMe free space");return a.QuadPart;}
std::string sha(const std::wstring&p){
    Handle f(::CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));require(f.h!=INVALID_HANDLE_VALUE,"Read executable");
    BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;
    require(::BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0,"SHA256 provider");
    NTSTATUS status=::BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0);
    if(status){::BCryptCloseAlgorithmProvider(alg,0);throw std::runtime_error("SHA256 create");}
    BYTE b[65536],digest[32];DWORD got=0;bool ok=true;
    for(;;){if(!::ReadFile(f.h,b,sizeof b,&got,nullptr)){ok=false;break;}if(!got)break;if(::BCryptHashData(hash,b,got,0)){ok=false;break;}}
    ok=ok&&::BCryptFinishHash(hash,digest,sizeof digest,0)==0;
    ::BCryptDestroyHash(hash);::BCryptCloseAlgorithmProvider(alg,0);require(ok,"SHA256 failed");
    char text[65];for(unsigned i=0;i<32;++i)sprintf_s(text+2*i,3,"%02x",digest[i]);return text;
}
struct History {
    std::mutex mutex;std::wstring folder;HANDLE file=INVALID_HANDLE_VALUE;uint64_t used=0,limit;unsigned rotations=0;
    History(const std::wstring&p,uint64_t cap):folder(p),limit(cap){open();}
    ~History(){if(file!=INVALID_HANDLE_VALUE)::CloseHandle(file);}
    void open(){file=::CreateFileW((folder+L"\\gui-actual.csv").c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);require(file!=INVALID_HANDLE_VALUE,"Create GUI history");const char* header="utc,qpc,pid,hwnd,phase,latency_ms,responded,error,dpi,awareness,width,height\r\n";writeAll(file,header,strlen(header));used=strlen(header);}
    void row(const std::string&s){std::lock_guard<std::mutex> lock(mutex);if(used+s.size()>limit){::CloseHandle(file);file=INVALID_HANDLE_VALUE;require(::MoveFileExW((folder+L"\\gui-actual.csv").c_str(),(folder+L"\\gui-anterior.csv").c_str(),MOVEFILE_REPLACE_EXISTING)!=FALSE,"Rotate own history");++rotations;open();}require(used+s.size()<=limit,"History row exceeds limit");writeAll(file,s.data(),s.size());used+=s.size();}
};
struct WriteQuota {HANDLE file;uint64_t limit,highest=0;bool exceeded=false;};
BOOL CALLBACK dumpCallback(PVOID param,MINIDUMP_CALLBACK_INPUT*in,MINIDUMP_CALLBACK_OUTPUT*out){
    WriteQuota&q=*static_cast<WriteQuota*>(param);
    switch(in->CallbackType){
    case IsProcessSnapshotCallback:out->Status=S_FALSE;return TRUE;
    case IoStartCallback:out->Status=S_FALSE;return TRUE;
    case IoWriteAllCallback:{
        if(in->Io.Offset>q.limit||in->Io.BufferBytes>q.limit-in->Io.Offset){q.exceeded=true;out->Status=HRESULT_FROM_WIN32(ERROR_DISK_FULL);return FALSE;}
        LARGE_INTEGER pos;pos.QuadPart=static_cast<LONGLONG>(in->Io.Offset);
        if(!::SetFilePointerEx(q.file,pos,nullptr,FILE_BEGIN)){out->Status=HRESULT_FROM_WIN32(::GetLastError());return FALSE;}
        const BYTE*b=static_cast<const BYTE*>(in->Io.Buffer);DWORD left=in->Io.BufferBytes;
        while(left){DWORD done=0;if(!::WriteFile(q.file,b,left,&done,nullptr)||!done){out->Status=HRESULT_FROM_WIN32(::GetLastError());return FALSE;}b+=done;left-=done;}
        q.highest=std::max(q.highest,in->Io.Offset+in->Io.BufferBytes);out->Status=S_OK;return TRUE;
    }
    case IoFinishCallback:out->Status=S_OK;return TRUE;
    default:return TRUE;
    }
}
int dumpChild(HANDLE target,DWORD pid,uint64_t created,const std::wstring&base,uint64_t limit,bool delay){
    require(::GetProcessId(target)==pid&&stamp(target)==created&&alive(target),"Dump target identity changed");
    cleanPath(base);HPSS snapshot=nullptr;
    PSS_CAPTURE_FLAGS flags=static_cast<PSS_CAPTURE_FLAGS>(PSS_CAPTURE_VA_CLONE|PSS_CAPTURE_THREADS|PSS_CAPTURE_THREAD_CONTEXT|PSS_CAPTURE_VA_SPACE|PSS_CAPTURE_HANDLES|PSS_CAPTURE_HANDLE_BASIC_INFORMATION);
    DWORD captureError=::PssCaptureSnapshot(target,flags,CONTEXT_ALL,&snapshot);
    if(captureError){smallFile(base+L"-error.json","{\"snapshot_error\":"+std::to_string(captureError)+"}");return 3;}
    smallFile(base+L"-snapshot-ready.txt",utc());
    if(delay)::Sleep(5000); // synthetic writer timeout, AFTER snapshot: never suspends the live target
    bool success=false;DWORD error=0;std::string mode;
    for(unsigned attempt=0;attempt<2&&!success;++attempt){
        mode=attempt?"lite":"full";std::wstring path=base+(attempt?L"-lite.dmp":L"-full.dmp");
        Handle file(::CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(file.h==INVALID_HANDLE_VALUE){error=::GetLastError();break;}
        WriteQuota quota{file.h,std::min(limit,attempt?64*MiB:FileLimit)};
        MINIDUMP_CALLBACK_INFORMATION callback={dumpCallback,&quota};
        MINIDUMP_TYPE type=static_cast<MINIDUMP_TYPE>(MiniDumpWithThreadInfo|MiniDumpWithUnloadedModules|MiniDumpWithFullMemoryInfo|MiniDumpWithProcessThreadData|MiniDumpWithDataSegs|(attempt?0:MiniDumpWithFullMemory)|MiniDumpIgnoreInaccessibleMemory);
        success=::MiniDumpWriteDump(reinterpret_cast<HANDLE>(snapshot),pid,file.h,type,nullptr,nullptr,&callback)!=FALSE;
        error=success?0 : ::GetLastError();::CloseHandle(file.h);file.h=INVALID_HANDLE_VALUE;
        if(!success)::DeleteFileW(path.c_str());
    }
    ::PssFreeSnapshot(::GetCurrentProcess(),snapshot);
    smallFile(base+L"-result.json","{\"success\":"+std::string(success?"true":"false")+",\"pid\":"+std::to_string(pid)+",\"mode\":\""+mode+"\",\"error\":"+std::to_string(error)+"}");
    return success?0:2;
}
struct JoiningThread : std::thread {
    JoiningThread() = default;
    JoiningThread& operator=(std::thread&& other){std::thread::operator=(std::move(other));return *this;}
    ~JoiningThread(){if(joinable())join();}
};
struct ProbeResult {bool replied=false;DWORD error=0;UINT dpi=0;int awareness=-1;RECT rect={};uint64_t start=0,end=0;};
struct Context {
    bool test=false;std::wstring scenario,folder,root,exe;HANDLE target=nullptr;DWORD pid=0;uint64_t created=0;
    HANDLE stop=::CreateEventW(nullptr,TRUE,FALSE,nullptr),done=::CreateEventW(nullptr,TRUE,FALSE,nullptr);
    HANDLE probeWake=::CreateEventW(nullptr,FALSE,FALSE,nullptr),probeDone=::CreateEventW(nullptr,TRUE,FALSE,nullptr);
    std::atomic<HWND> targetWindow{nullptr};HWND ui=nullptr,status=nullptr;ProbeResult probe;uint64_t frequency=0;
    std::atomic<unsigned> attempts{0},captures{0},failures{0},timeouts{0},childTimeouts{0},samples{0},startupTimeouts{0};
    std::atomic<bool> closing{false},abandoned{false},targetAliveAfterTimeout{false},dumpBusy{false};std::atomic<const char*> reason{"target_exit"};
};
// Identities from resource.h / MuleToolBarCtrl.h in the pinned client.
// Toolbar may be reparented into a rebar: inspect descendants, not just children.
BOOL CALLBACK findToolbar(HWND w,LPARAM value){
    if(::GetDlgCtrlID(w)!=16127)return TRUE;
    wchar_t cls[128];if(::GetClassNameW(w,cls,128)&&!wcscmp(cls,TOOLBARCLASSNAMEW)){
        *reinterpret_cast<bool*>(value)=true;return FALSE;
    }return TRUE;
}
bool mainMarkers(HWND w){
    HWND status=::GetDlgItem(w,100);wchar_t cls[128];
    if(!status||!::GetClassNameW(status,cls,128)||wcscmp(cls,STATUSCLASSNAMEW))return false;
    bool toolbar=false;::EnumChildWindows(w,findToolbar,reinterpret_cast<LPARAM>(&toolbar));return toolbar;
}
BOOL CALLBACK findWindow(HWND w,LPARAM value){
    Context&c=*reinterpret_cast<Context*>(value);DWORD pid=0;::GetWindowThreadProcessId(w,&pid);
    if(pid!=c.pid||::GetWindow(w,GW_OWNER)!=nullptr)return TRUE;
    wchar_t cls[128];if(::GetClassNameW(w,cls,128)&&!wcscmp(cls,c.test?L"EmuleHangFixture":L"#32770")&&mainMarkers(w)){
        c.targetWindow=w;return FALSE;
    }return TRUE;
}
unsigned __stdcall probeThread(void*param){
    Context&c=*static_cast<Context*>(param);HANDLE waits[]={c.stop,c.probeWake};
    for(;;){if(::WaitForMultipleObjects(2,waits,FALSE,INFINITE)!=WAIT_OBJECT_0+1)return 0;
        ProbeResult r;r.start=tick();DWORD_PTR reply=0;::SetLastError(0);
        r.replied=::SendMessageTimeoutW(c.targetWindow,WM_NULL,0,0,SMTO_BLOCK|SMTO_ABORTIFHUNG|SMTO_ERRORONEXIT,1000,&reply)!=0;r.error=r.replied?0 : ::GetLastError();
        if(r.replied){DWORD pid=0;::GetWindowThreadProcessId(c.targetWindow,&pid);if(pid!=c.pid){r.replied=false;r.error=ERROR_INVALID_WINDOW_HANDLE;}
            typedef UINT(WINAPI*Dpi)(HWND);typedef HANDLE(WINAPI*DpiContext)(HWND);typedef int(WINAPI*Aware)(HANDLE);
            HMODULE user=::GetModuleHandleW(L"user32.dll");Dpi dpi=reinterpret_cast<Dpi>(::GetProcAddress(user,"GetDpiForWindow"));
            DpiContext context=reinterpret_cast<DpiContext>(::GetProcAddress(user,"GetWindowDpiAwarenessContext"));Aware aware=reinterpret_cast<Aware>(::GetProcAddress(user,"GetAwarenessFromDpiAwarenessContext"));
            if(dpi)r.dpi=dpi(c.targetWindow);if(context&&aware)r.awareness=aware(context(c.targetWindow));::GetWindowRect(c.targetWindow,&r.rect);
        }
        r.end=tick();c.probe=r;::SetEvent(c.probeDone);
    }
}
void postStatus(Context&c){if(c.ui)::PostMessageW(c.ui,WM_APP+1,0,0);}
void history(History&h,Context&c,const char*phase,double ms,const ProbeResult&r){
    char row[512];sprintf_s(row,"%s,%llu,%lu,%llu,%s,%.3f,%u,%lu,%u,%d,%ld,%ld\r\n",utc().c_str(),tick(),c.pid,static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(c.targetWindow.load())),phase,ms,r.replied?1:0,r.error,r.dpi,r.awareness,r.rect.right-r.rect.left,r.rect.bottom-r.rect.top);h.row(row);
}
bool runDump(Context&c,History&h){
    if(c.attempts>=2||c.abandoned||!alive(c.target)||::WaitForSingleObject(c.stop,0)==WAIT_OBJECT_0)return false;
    PROCESS_MEMORY_COUNTERS_EX memory={};memory.cb=sizeof memory;
    if(!::GetProcessMemoryInfo(c.target,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),sizeof memory)||memory.PrivateUsage>1024*MiB){++c.failures;c.abandoned=true;history(h,c,"memory_limit",0,ProbeResult{});return false;}
    uint64_t used=treeBytes(c.root),free=freeBytes(c.root);uint64_t reserve=c.test?0:Reserve;
    if(used+16*MiB>=RootLimit||free<=reserve+64*MiB){++c.failures;c.abandoned=true;history(h,c,"space_limit",0,ProbeResult{});return false;}
    uint64_t limit=std::min(FileLimit,std::min(RootLimit-used-16*MiB,free-reserve));if(c.test&&c.scenario==L"quota")limit=4096;if(c.test&&c.scenario==L"fallback")limit=2*MiB;
    ++c.attempts;postStatus(c);std::wstring base=c.folder+L"\\pausa-"+std::to_wstring(c.attempts);
    history(h,c,"capture_begin",0,ProbeResult{});
    std::wstring cmd=quote(self())+L" --dump "+std::to_wstring(reinterpret_cast<uintptr_t>(c.target))+L" "+std::to_wstring(c.pid)+L" "+std::to_wstring(c.created)+L" "+quote(base)+L" "+std::to_wstring(limit)+L" "+(c.test&&c.scenario==L"timeout"?L"1":L"0");
    SIZE_T size=0;::InitializeProcThreadAttributeList(nullptr,1,0,&size);std::vector<BYTE> storage(size);
    STARTUPINFOEXW si={};si.StartupInfo.cb=sizeof si;si.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    require(::InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&size)!=FALSE,"Dumper handle list");
    HANDLE inherited=c.target;require(::UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,&inherited,sizeof inherited,nullptr,nullptr)!=FALSE,"Dumper inherited handle");
    PROCESS_INFORMATION process={};BOOL launched=::CreateProcessW(self().c_str(),&cmd[0],nullptr,nullptr,TRUE,EXTENDED_STARTUPINFO_PRESENT|CREATE_NO_WINDOW,nullptr,nullptr,&si.StartupInfo,&process);
    ::DeleteProcThreadAttributeList(si.lpAttributeList);require(launched!=FALSE,"Start isolated snapshot writer");Handle child(process.hProcess),thread(process.hThread);
    // Synthetic deadline must exceed one 1 s probe plus 0.5 s cadence.
    DWORD deadline=c.test&&c.scenario==L"timeout"?3000:20000;
    DWORD waited=::WaitForSingleObject(child.h,deadline);
    if(waited==WAIT_TIMEOUT){
        ++c.childTimeouts;c.targetAliveAfterTimeout=alive(c.target);
        // Only a writer known to have FINISHED capturing a PSS snapshot may be killed.
        // No SuspendThread/ResumeThread/TerminateProcess is ever used on the live client.
        if(exists(base+L"-snapshot-ready.txt")){::TerminateProcess(child.h,ERROR_TIMEOUT);::WaitForSingleObject(child.h,5000);::DeleteFileW((base+L"-full.dmp").c_str());::DeleteFileW((base+L"-lite.dmp").c_str());}
        else c.abandoned=true; // don't abort a snapshot operation; leave one bounded child to finish
        ++c.failures;history(h,c,"snapshot_writer_timeout",0,ProbeResult{});return false;
    }
    DWORD code=1;::GetExitCodeProcess(child.h,&code);bool success=code==0;
    if(success)++c.captures;else ++c.failures;
    history(h,c,success?"capture_end":"capture_failed",0,ProbeResult{});postStatus(c);return success;
}
unsigned __stdcall monitor(void*param){
    Context&c=*static_cast<Context*>(param);
    try{
        History h(c.folder,4*MiB);history(h,c,"startup",0,ProbeResult{});
        uint64_t sessionStart=::GetTickCount64();
        while(!c.targetWindow&&alive(c.target)&&::WaitForSingleObject(c.stop,100)==WAIT_TIMEOUT){::EnumWindows(findWindow,reinterpret_cast<LPARAM>(&c));if(::GetTickCount64()-sessionStart>180000){c.reason="startup_no_window";break;}}
        if(c.targetWindow){Handle probe(reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,probeThread,&c,0,nullptr)));require(probe.h!=nullptr,"Start independent GUI probe");
            bool armed=false,outstanding=false,capturedEpisode=false;unsigned good=0;uint64_t probeBegan=0,missingSince=0;JoiningThread capture;
            history(h,c,"window_selected",0,ProbeResult{});
            while(alive(c.target)&&::WaitForSingleObject(c.stop,0)==WAIT_TIMEOUT){
                if(::GetTickCount64()-sessionStart>=8ULL*60*60*1000){c.reason="session_time_limit";break;}
                if(c.test&&c.scenario==L"closing"&&::GetTickCount64()-sessionStart>2200){c.closing=true;c.reason="requested_close";history(h,c,"requested_close",0,ProbeResult{});::PostMessageW(c.targetWindow,WM_CLOSE,0,0);break;}
                if(!c.targetWindow){
                    ::EnumWindows(findWindow,reinterpret_cast<LPARAM>(&c));
                    if(c.targetWindow){history(h,c,"window_selected",0,ProbeResult{});missingSince=0;}
                    else if(::GetTickCount64()-missingSince>180000){c.reason="main_window_missing";break;}
                    else {::WaitForSingleObject(c.stop,100);continue;}
                }
                if(!outstanding){::ResetEvent(c.probeDone);probeBegan=tick();::SetEvent(c.probeWake);outstanding=true;}
                HANDLE waits[]={c.stop,c.target,c.probeDone};DWORD wait=::WaitForMultipleObjects(3,waits,FALSE,1200);ProbeResult r;
                bool complete=wait==WAIT_OBJECT_0+2;
                if(wait==WAIT_OBJECT_0||wait==WAIT_OBJECT_0+1)break;
                if(complete){r=c.probe;outstanding=false;}else{r.start=probeBegan;r.end=tick();r.error=ERROR_TIMEOUT;}
                double ms=static_cast<double>(r.end-r.start)*1000/static_cast<double>(c.frequency);++c.samples;
                if(complete&&!r.replied&&r.error==ERROR_INVALID_WINDOW_HANDLE){history(h,c,"window_lost",ms,r);c.targetWindow=nullptr;armed=false;good=0;missingSince=::GetTickCount64();continue;}
                if(r.replied){++good;if(good>=3&&capturedEpisode){capturedEpisode=false;history(h,c,"pause_rearmed",ms,r);}if(good>=3&&!armed){armed=true;history(h,c,"armed",ms,r);}history(h,c,armed?"sample":"startup_sample",ms,r);}
                else {good=0;if(armed)++c.timeouts;else ++c.startupTimeouts;history(h,c,armed?(complete?"no_response":"probe_api_wait"):"startup_wait",ms,r);}
                if(armed&&!r.replied&&!capturedEpisode&&!c.dumpBusy&&c.attempts<2&&!c.abandoned){capturedEpisode=true;if(capture.joinable())capture.join();c.dumpBusy=true;capture=std::thread([&c,&h](){try{runDump(c,h);}catch(const std::exception&){++c.failures;c.abandoned=true;}c.dumpBusy=false;});}
                postStatus(c);if(::WaitForSingleObject(c.stop,500)==WAIT_OBJECT_0)break;
            }
            ::SetEvent(c.stop);::SetEvent(c.probeWake);::WaitForSingleObject(probe.h,1500);if(capture.joinable())capture.join();
        }
        history(h,c,c.closing?"requested_close":"monitor_end",0,ProbeResult{});
        std::string result="{\"pid\":"+std::to_string(c.pid)+",\"samples\":"+std::to_string(c.samples)+",\"startup_timeouts\":"+std::to_string(c.startupTimeouts)+",\"timeouts\":"+std::to_string(c.timeouts)+",\"attempts\":"+std::to_string(c.attempts)+",\"captures\":"+std::to_string(c.captures)+",\"failures\":"+std::to_string(c.failures)+",\"writer_timeouts\":"+std::to_string(c.childTimeouts)+",\"target_alive_after_writer_timeout\":"+(c.targetAliveAfterTimeout?"true":"false")+",\"reason\":\""+c.reason.load()+"\"}";
        smallFile(c.folder+L"\\monitor-result.json",result);
    }catch(const std::exception&e){try{smallFile(c.folder+L"\\monitor-error.txt",e.what());}catch(...){} }
    ::SetEvent(c.done);if(c.ui)::PostMessageW(c.ui,WM_APP+2,0,0);return 0;
}
LRESULT CALLBACK uiProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    Context*c=reinterpret_cast<Context*>(::GetWindowLongPtrW(w,GWLP_USERDATA));
    if(m==WM_NCCREATE){c=static_cast<Context*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);::SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(c));}
    if(c)switch(m){
    case WM_APP+1:{std::wstring s=L"Capturas: "+std::to_wstring(c->captures)+L" / 2. El historial GUI se guarda en C:.";::SetWindowTextW(c->status,s.c_str());return 0;}
    case WM_COMMAND:
        if(LOWORD(wp)==1){::ShellExecuteW(w,L"open",c->folder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);return 0;}
        if(LOWORD(wp)==2){c->closing=true;c->reason="requested_close";::SetEvent(c->stop);if(c->targetWindow)::PostMessageW(c->targetWindow,WM_CLOSE,0,0);::EnableWindow(reinterpret_cast<HWND>(lp),FALSE);return 0;}
        if(LOWORD(wp)==3){c->reason="detached_by_user";::SetEvent(c->stop);return 0;}break;
    case WM_APP+2:if(c->test)::DestroyWindow(w);else {std::wstring text=L"Vigilancia terminada ("+std::wstring(c->reason.load(),c->reason.load()+strlen(c->reason.load()))+L"). Archivos guardados en C:.";::SetWindowTextW(c->status,text.c_str());}return 0;
    case WM_CLOSE:c->reason="detached_by_user";::SetEvent(c->stop);::DestroyWindow(w);return 0;
    case WM_DESTROY: ::PostQuitMessage(0);return 0;
    }
    return ::DefWindowProcW(w,m,wp,lp);
}
volatile LONG fixtureStop=0,fixtureCount=0;std::wstring fixtureCase,fixtureFolder;unsigned fixturePauses=0;bool replacing=false;
unsigned __stdcall flood(void*){uint64_t ring[8192]={};unsigned n=0;while(!::InterlockedCompareExchange(&fixtureStop,0,0)){ring[n%8192]=n;++n;::InterlockedIncrement(&fixtureCount);if(n%100000==0)::Sleep(1);}return static_cast<unsigned>(ring[0]&0xffff);}
HWND fixtureWindow();
LRESULT CALLBACK fixtureProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
    if(m==WM_TIMER){
        if(wp==1){::KillTimer(w,1);++fixturePauses;::Sleep(fixtureCase==L"repeated"?24000:4000);}
        if(wp==2)::DestroyWindow(w);
        if(wp==3){replacing=true;::DestroyWindow(w);HWND next=fixtureWindow();::SetTimer(next,1,2200,nullptr);::SetTimer(next,2,9000,nullptr);replacing=false;}
        if(wp==4)::DestroyWindow(w);
        if(wp==5&&exists(fixtureFolder+L"\\pausa-1-result.json")){::KillTimer(w,5);::SetTimer(w,6,2500,nullptr);}
        if(wp==6){::KillTimer(w,6);++fixturePauses;::Sleep(4000);::SetTimer(w,2,2500,nullptr);}
        return 0;
    }
    if(m==WM_CLOSE){if(fixtureCase==L"closing")::Sleep(2500);::DestroyWindow(w);return 0;}
    if(m==WM_DESTROY){if(!replacing&&!::GetWindowLongPtrW(w,GWLP_USERDATA))::PostQuitMessage(0);return 0;}
    return ::DefWindowProcW(w,m,wp,lp);
}
HWND fixtureWindow(){
    HINSTANCE module=::GetModuleHandleW(nullptr);
    HWND w=::CreateWindowW(L"EmuleHangFixture",L"Synthetic owned fixture",WS_OVERLAPPEDWINDOW,0,0,400,200,nullptr,nullptr,module,nullptr);require(w!=nullptr,"Fixture window");
    require(::CreateWindowW(STATUSCLASSNAMEW,L"",WS_CHILD,0,0,100,20,w,reinterpret_cast<HMENU>(100),module,nullptr)!=nullptr,"Fixture status marker");
    HWND rebar=::CreateWindowW(L"STATIC",L"",WS_CHILD,0,0,100,20,w,nullptr,module,nullptr);require(rebar!=nullptr,"Fixture nested container");
    require(::CreateWindowW(TOOLBARCLASSNAMEW,L"",WS_CHILD,0,0,100,20,rebar,reinterpret_cast<HMENU>(16127),module,nullptr)!=nullptr,"Fixture toolbar marker");
    return w;
}
int fixture(const std::wstring&scenario,const std::wstring&folder){
    fixtureCase=scenario;fixtureFolder=folder;INITCOMMONCONTROLSEX init={sizeof init,ICC_BAR_CLASSES};require(::InitCommonControlsEx(&init)!=FALSE,"Fixture common controls");
    WNDCLASSW wc={};wc.lpfnWndProc=fixtureProc;wc.hInstance=::GetModuleHandleW(nullptr);wc.lpszClassName=L"EmuleHangFixture";require(::RegisterClassW(&wc)!=0,"Fixture window class");
    HWND w=fixtureWindow();
    if(scenario==L"decoy"){
        HWND decoy=::CreateWindowW(wc.lpszClassName,L"Synthetic transient dialog",WS_OVERLAPPEDWINDOW,0,0,400,200,nullptr,nullptr,wc.hInstance,nullptr);require(decoy!=nullptr,"Transient decoy");
        ::SetWindowLongPtrW(decoy,GWLP_USERDATA,1);::SetWindowPos(decoy,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);::SetTimer(decoy,4,3000,nullptr);
    }
    Handle worker(reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,flood,nullptr,0,nullptr)));require(worker.h!=nullptr,"Fixture event flood");
    if(scenario==L"startup")::Sleep(2700);
    if(scenario==L"episodes"||scenario==L"hang"||scenario==L"quota"||scenario==L"timeout"||scenario==L"fallback"||scenario==L"repeated"||scenario==L"decoy")::SetTimer(w,1,scenario==L"decoy"?4000:2200,nullptr);
    if(scenario==L"replacement")::SetTimer(w,3,3000,nullptr);
    if(scenario==L"episodes")::SetTimer(w,5,100,nullptr);
    ::SetTimer(w,2,scenario==L"repeated"?30000:scenario==L"episodes"?60000:scenario==L"decoy"?11000:9000,nullptr);MSG msg;while(::GetMessageW(&msg,nullptr,0,0)>0){::TranslateMessage(&msg);::DispatchMessageW(&msg);}
    ::InterlockedExchange(&fixtureStop,1);::WaitForSingleObject(worker.h,2000);
    smallFile(folder+L"\\fixture-result.json","{\"pid\":"+std::to_string(::GetCurrentProcessId())+",\"events\":"+std::to_string(fixtureCount)+",\"pauses\":"+std::to_string(fixturePauses)+",\"graceful\":true}");return 0;
}
bool existingEmule(){Handle snapshot(::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));require(snapshot.h!=INVALID_HANDLE_VALUE,"Process list");PROCESSENTRY32W e={};e.dwSize=sizeof e;if(::Process32FirstW(snapshot.h,&e))do{if(!_wcsicmp(e.szExeFile,L"emule.exe"))return true;}while(::Process32NextW(snapshot.h,&e));return false;}
std::wstring defaultRoot(){wchar_t b[32768];DWORD n=::GetEnvironmentVariableW(L"LOCALAPPDATA",b,32768);require(n&&n<32768,"LocalAppData");std::wstring root=full(std::wstring(b)+L"\\eMule-HangCapture");cleanPath(root);return root;}
int watch(const std::wstring&exe,const std::wstring&root,bool test,const std::wstring&scenario){
    cleanPath(root);mkdir(root);
    Handle lock(::CreateFileW((root+L"\\monitor.lock").c_str(),GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr));require(lock.h!=INVALID_HANDLE_VALUE,"Another capture monitor is active");
    if(!test){require(!existingEmule(),"Cierra cualquier eMule antes de iniciar la prueba");require(sha(exe)==ClientHash,"El EXE no corresponde al candidato 34f477c");require(treeBytes(root)+64*MiB<RootLimit&&freeBytes(root)>Reserve+64*MiB,"Conserva las capturas: falta espacio/cuota en C:");}
    Context*c=new Context;c->test=test;c->scenario=scenario;c->root=root;c->exe=exe;
    std::string time=utc();std::replace(time.begin(),time.end(),':','-');std::wstring name(time.begin(),time.end());
    c->folder=root+L"\\"+name+L"-"+std::to_wstring(::GetCurrentProcessId());require(::CreateDirectoryW(c->folder.c_str(),nullptr)!=FALSE,"Fresh capture session");
    SECURITY_ATTRIBUTES security={sizeof security,nullptr,TRUE};STARTUPINFOW si={};si.cb=sizeof si;si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=test?SW_HIDE:SW_SHOWNORMAL;PROCESS_INFORMATION pi={};
    std::wstring cmd=quote(exe)+(test?L" --fixture "+scenario+L" "+quote(c->folder):L"");
    require(::CreateProcessW(exe.c_str(),&cmd[0],&security,nullptr,FALSE,0,nullptr,parent(exe).c_str(),&si,&pi)!=FALSE,"Start owned test process");
    c->target=pi.hProcess;c->pid=pi.dwProcessId;::CloseHandle(pi.hThread);c->created=stamp(c->target);LARGE_INTEGER freq;::QueryPerformanceFrequency(&freq);c->frequency=static_cast<uint64_t>(freq.QuadPart);
    smallFile(c->folder+L"\\session.json","{\"pid\":"+std::to_string(c->pid)+",\"creation_filetime\":"+std::to_string(c->created)+",\"qpc_frequency\":"+std::to_string(c->frequency)+",\"image\":"+json(exe)+",\"test\":"+(test?"true":"false")+",\"client_source\":\"34f477c\",\"client_sha256\":\""+ClientHash+"\",\"client_pdb_guid\":\"44b3a83c-5130-4177-8b19-fd0cb3f13cb7\",\"max_dump_files\":2}");
    WNDCLASSW wc={};wc.lpfnWndProc=uiProc;wc.hInstance=::GetModuleHandleW(nullptr);wc.lpszClassName=L"EmuleHangWatch";wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);require(::RegisterClassW(&wc)!=0,"Monitor window class");
    c->ui=::CreateWindowW(wc.lpszClassName,L"Captura automatica de pausas eMule",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,650,245,nullptr,nullptr,wc.hInstance,c);require(c->ui!=nullptr,"Monitor window");
    ::CreateWindowW(L"STATIC",L"Deja esta ventana abierta mientras pruebas eMule.\nPara acabar, usa Finalizar prueba: primero detiene las capturas y despues pide a eMule cerrar normalmente.",WS_CHILD|WS_VISIBLE,18,16,600,48,c->ui,nullptr,wc.hInstance,nullptr);
    c->status=::CreateWindowW(L"STATIC",L"Esperando al arranque; no se capturan pausas de inicio.",WS_CHILD|WS_VISIBLE,18,80,600,25,c->ui,nullptr,wc.hInstance,nullptr);
    ::CreateWindowW(L"BUTTON",L"Ver capturas en C:",WS_CHILD|WS_VISIBLE,18,125,170,32,c->ui,reinterpret_cast<HMENU>(1),wc.hInstance,nullptr);
    ::CreateWindowW(L"BUTTON",L"Finalizar prueba y cerrar eMule",WS_CHILD|WS_VISIBLE,198,125,240,32,c->ui,reinterpret_cast<HMENU>(2),wc.hInstance,nullptr);
    ::CreateWindowW(L"BUTTON",L"Solo detener vigilancia",WS_CHILD|WS_VISIBLE,448,125,175,32,c->ui,reinterpret_cast<HMENU>(3),wc.hInstance,nullptr);
    if(!test)::ShowWindow(c->ui,SW_SHOWNORMAL);
    Handle task(reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,monitor,c,0,nullptr)));require(task.h!=nullptr,"Start monitor thread");MSG message;
    while(::GetMessageW(&message,nullptr,0,0)>0){::TranslateMessage(&message);::DispatchMessageW(&message);}
    ::SetEvent(c->stop);::WaitForSingleObject(task.h,30000);
    if(test){::WaitForSingleObject(c->target,12000);return exists(c->folder+L"\\monitor-error.txt")?1:0;}
    return 0;
}
int bootstrap(const std::wstring&client){
    std::wstring exe=full(client);require(!_wcsicmp(exe.substr(exe.find_last_of(L"\\")+1).c_str(),L"emule.exe"),"Expected portable emule.exe");require(sha(exe)==ClientHash,"Esta copia no es el candidato 34f477c");
    std::wstring root=defaultRoot();mkdir(root);std::wstring tools=root+L"\\herramientas";mkdir(tools);std::string digest=sha(self());std::wstring version(digest.begin(),digest.begin()+16);std::wstring dir=tools+L"\\"+version;mkdir(dir);std::wstring copy=dir+L"\\EmuleHangWatch.exe";
    if(!exists(copy))require(::CopyFileW(self().c_str(),copy.c_str(),TRUE)!=FALSE,"Copy watcher to NVMe");require(sha(copy)==digest,"Watcher copy mismatch");
    STARTUPINFOW si={};si.cb=sizeof si;PROCESS_INFORMATION pi={};std::wstring cmd=quote(copy)+L" --watch "+quote(exe);
    require(::CreateProcessW(copy.c_str(),&cmd[0],nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi)!=FALSE,"Launch watcher on NVMe");::CloseHandle(pi.hThread);::CloseHandle(pi.hProcess);return 0;
}
int unit(const std::wstring&root){mkdir(root);std::wstring folder=root+L"\\unit";require(::CreateDirectoryW(folder.c_str(),nullptr)!=FALSE,"Fresh unit output");unsigned rotations=0;
    {History h(folder,512);for(unsigned i=0;i<1000;++i)h.row("2026-01-01T00:00:00Z,123,456,789,sample,1.000,1,0,96,0,800,600\r\n");rotations=h.rotations;}
    require(rotations>10&&treeBytes(folder)<=1024,"Bounded rotating GUI history");
    Handle file(::CreateFileW((folder+L"\\quota.bin").c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,0,nullptr));require(file.h!=INVALID_HANDLE_VALUE,"Quota test file");WriteQuota quota{file.h,1024};BYTE data[512]={};MINIDUMP_CALLBACK_INPUT in={};MINIDUMP_CALLBACK_OUTPUT out={};in.CallbackType=IoWriteAllCallback;in.Io.Buffer=data;in.Io.BufferBytes=512;in.Io.Offset=0;
    require(dumpCallback(&quota,&in,&out)&&out.Status==S_OK,"Quota writes allowed prefix");in.Io.Offset=800;
    require(!dumpCallback(&quota,&in,&out)&&quota.exceeded,"Quota rejects crossing limit");LARGE_INTEGER size;require(::GetFileSizeEx(file.h,&size)&&size.QuadPart==512,"Quota never grows beyond cap");
    smallFile(folder+L"\\unit-result.json","{\"rotation\":true,\"quota\":true}");return 0;
}
}
int wmain(int argc,wchar_t**argv){
    bool test=argc>1&&(!wcscmp(argv[1],L"--test")||!wcscmp(argv[1],L"--fixture")||!wcscmp(argv[1],L"--unit")||!wcscmp(argv[1],L"--dump"));
    try{
        typedef BOOL(WINAPI*SetAware)(HANDLE);SetAware aware=reinterpret_cast<SetAware>(::GetProcAddress(::GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));if(aware)aware(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)));
        int code=1;
        if(argc==3&&!wcscmp(argv[1],L"--bootstrap"))code=bootstrap(argv[2]);
        else if(argc==3&&!wcscmp(argv[1],L"--watch"))code=watch(full(argv[2]),defaultRoot(),false,L"");
        else if(argc==4&&!wcscmp(argv[1],L"--test"))code=watch(self(),full(argv[3]),true,argv[2]);
        else if(argc==4&&!wcscmp(argv[1],L"--fixture"))code=fixture(argv[2],full(argv[3]));
        else if(argc==3&&!wcscmp(argv[1],L"--unit"))code=unit(full(argv[2]));
        else if(argc==8&&!wcscmp(argv[1],L"--dump"))code=dumpChild(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(_wcstoui64(argv[2],nullptr,10))),wcstoul(argv[3],nullptr,10),_wcstoui64(argv[4],nullptr,10),full(argv[5]),_wcstoui64(argv[6],nullptr,10),!wcscmp(argv[7],L"1"));
        else throw std::runtime_error("Use INICIAR_CAPTURA.cmd");
        ::ExitProcess(static_cast<UINT>(code));
    }catch(const std::exception&e){if(!test)::MessageBoxA(nullptr,e.what(),"Captura eMule: no iniciada",MB_OK|MB_ICONERROR);return 1;}
}
