// SPDX-License-Identifier: GPL-2.0-or-later
// Owned preference bytes only. No CIni, CPreferences or GUI pointer on this thread.
#pragma once
#include <windows.h>
#include <process.h>
#include <memory>
#include <string>
#include <vector>
#include <utility>
#include <algorithm>
#include "DownloadIoDiagnostics.h"
namespace AsyncPreferences {
enum Stage { Validate=1, OpenTemporary, WriteTemporary, FlushTemporary, CloseTemporary, Backup, Replace, Directory, Done };
class Request {
public:
    Request(std::wstring path,std::vector<BYTE> bytes,bool identity=false,bool directory=false)
        :path(std::move(path)),bytes(std::move(bytes)),identity(identity),directory(directory),done(0),submitted(0),error(ERROR_IO_PENDING),stage(Validate){}
    const std::wstring path;
    const std::vector<BYTE> bytes;
    const bool identity,directory;
    bool Finished()const{return ::InterlockedCompareExchange(&done,0,0)!=0;}
    DWORD Error()const{return Finished()?error:ERROR_IO_PENDING;}
    Stage CurrentStage()const{return static_cast<Stage>(::InterlockedCompareExchange(&stage,0,0));}
    void Wait()const{while(!Finished())::Sleep(10);} // explicit recovery/shutdown barriers only
private:
    friend class Service;
    mutable volatile LONG done;
    volatile LONG submitted;
    DWORD error;
    mutable volatile LONG stage;
};
class Service {
public:
    static const size_t MaxBytes=16*1024*1024;
    typedef BOOL(WINAPI* Hook)(Stage,const Request&);
    typedef BOOL(WINAPI* Writer)(HANDLE,LPCVOID,DWORD,LPDWORD,LPOVERLAPPED);
    explicit Service(Hook hook=nullptr,Writer writer=::WriteFile):wake(nullptr),thread(nullptr),stopping(false),initError(0),hook(hook),writer(writer){
        ready=::InitializeCriticalSectionAndSpinCount(&lock,0)!=FALSE;
        if(!ready){initError=ERROR_NOT_ENOUGH_MEMORY;return;}
        wake=::CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!wake)initError=::GetLastError();
    }
    ~Service(){Stop();if(thread)::CloseHandle(thread);if(wake)::CloseHandle(wake);if(ready)::DeleteCriticalSection(&lock);}
    bool Submit(const std::shared_ptr<Request>& job,DWORD& error){
        error=0;if(initError){error=initError;return false;}
        if(!job||job->path.empty()||job->bytes.size()>MaxBytes||(job->identity&&job->bytes.size()<17)||job->Finished()){error=ERROR_INVALID_PARAMETER;return false;}
        Guard guard(lock);if(stopping){error=ERROR_SHUTDOWN_IN_PROGRESS;return false;}if(current){error=ERROR_BUSY;return false;}
        if(!thread){thread=reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,Entry,this,0,nullptr));if(!thread){error=ERROR_NOT_ENOUGH_MEMORY;return false;}}
        if(::InterlockedCompareExchange(&job->submitted,1,0)){error=ERROR_INVALID_PARAMETER;return false;}
        current=job;::SetEvent(wake);return true;
    }
    void Stop(){if(!ready)return;HANDLE join;{Guard guard(lock);stopping=true;join=thread;if(wake)::SetEvent(wake);}if(join)::WaitForSingleObject(join,INFINITE);}
private:
    struct Guard{CRITICAL_SECTION& cs;explicit Guard(CRITICAL_SECTION& c):cs(c){::EnterCriticalSection(&cs);}~Guard(){::LeaveCriticalSection(&cs);}};
    struct Handle{
        HANDLE h;explicit Handle(HANDLE value):h(value){}~Handle(){if(h!=INVALID_HANDLE_VALUE)::CloseHandle(h);}
        DWORD Close(){HANDLE old=h;h=INVALID_HANDLE_VALUE;return ::CloseHandle(old) ? 0 : ::GetLastError();}
    };
    bool Step(Request& r,Stage s,DWORD& error){
        ::InterlockedExchange(&r.stage,s);DownloadIoDiagnostics::Record(DownloadIoDiagnostics::PreferencesStage,0,&r,s,r.bytes.size());
        if(hook&&!hook(s,r)){error=::GetLastError();if(!error)error=ERROR_WRITE_FAULT;return false;}return true;
    }
    DWORD Execute(Request& r){
        DownloadIoDiagnostics::Scope diagnostic(DownloadIoDiagnostics::PreferencesIO,&r);
        DWORD error=0;if(!Step(r,Validate,error))return error;
        if(r.directory){
            if(!Step(r,Directory,error))return error;
            if(!::CreateDirectoryW(r.path.c_str(),nullptr)){
                error=::GetLastError();if(error!=ERROR_ALREADY_EXISTS)return error;
                DWORD attr=::GetFileAttributesW(r.path.c_str());if(attr==INVALID_FILE_ATTRIBUTES)return ::GetLastError();
                if(!(attr&FILE_ATTRIBUTE_DIRECTORY))return ERROR_DIRECTORY;
                error=0; // an existing directory is success, not ERROR_ALREADY_EXISTS
            }
            Step(r,Done,error);return error;
        }
        bool preserveBackup=false;
        if(r.identity){
            Handle previous(::CreateFileW(r.path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr));
            if(previous.h!=INVALID_HANDLE_VALUE){
                BYTE identity[17]={};DWORD got=0;LARGE_INTEGER size={};
                if(!::GetFileSizeEx(previous.h,&size)||!::ReadFile(previous.h,identity,17,&got,nullptr))return ::GetLastError();
                bool same=got==17&&size.QuadPart>=static_cast<LONGLONG>(r.bytes.size())&&std::equal(identity,identity+17,r.bytes.begin());
                preserveBackup=got<17||size.QuadPart<static_cast<LONGLONG>(r.bytes.size());
                error=previous.Close();if(error)return error;
                if(same){Step(r,Done,error);return error;}
            }else{error=::GetLastError();if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return error;error=0;}
        }
        const std::wstring temporary=r.path+L".tmp",backup=r.path+L".bak";
        if(!Step(r,OpenTemporary,error))return error;
        Handle file(::CreateFileW(temporary.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(file.h==INVALID_HANDLE_VALUE)return ::GetLastError();
        if(!Step(r,WriteTemporary,error))return error;
        for(size_t offset=0;offset<r.bytes.size();){
            DWORD count=static_cast<DWORD>((std::min)(r.bytes.size()-offset,size_t(1024*1024))),got=0;
            if(!writer(file.h,r.bytes.data()+offset,count,&got,nullptr)){error=::GetLastError();return error?error:ERROR_WRITE_FAULT;}
            if(!got||got>count)return ERROR_WRITE_FAULT;offset+=got;
        }
        if(!Step(r,FlushTemporary,error))return error;
        if(!::FlushFileBuffers(file.h))return ::GetLastError();
        if(!Step(r,CloseTemporary,error))return error;
        error=file.Close();if(error)return error;
        if(!Step(r,Backup,error))return error;
        if(!preserveBackup&&!::CopyFileW(r.path.c_str(),backup.c_str(),FALSE)){
            error=::GetLastError();if(error!=ERROR_FILE_NOT_FOUND)return error;error=0;
        }
        if(!Step(r,Replace,error))return error;
        if(!::MoveFileExW(temporary.c_str(),r.path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return ::GetLastError();
        Step(r,Done,error);return error;
    }
    static unsigned __stdcall Entry(void* p){::SetThreadPriority(::GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);return static_cast<Service*>(p)->Run();}
    unsigned Run(){for(;;){
        ::WaitForSingleObject(wake,INFINITE);std::shared_ptr<Request> job;
        {Guard guard(lock);job=current;if(!job){if(stopping)return 0;continue;}}
        DWORD error=0;try{error=Execute(*job);}catch(const std::bad_alloc&){error=ERROR_NOT_ENOUGH_MEMORY;}catch(...){error=ERROR_UNHANDLED_EXCEPTION;}
        {Guard guard(lock);current.reset();}job->error=error;::InterlockedExchange(&job->done,1);
        {Guard guard(lock);if(stopping&&!current)return 0;}
    }}
    Service(const Service&)=delete;Service&operator=(const Service&)=delete;
    CRITICAL_SECTION lock;HANDLE wake,thread;bool ready,stopping;DWORD initError;Hook hook;Writer writer;std::shared_ptr<Request> current;
};
}
