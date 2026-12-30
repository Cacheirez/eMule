// SPDX-License-Identifier: GPL-2.0-or-later
// Owned snapshots only: no CPartFile, MFC object or UI pointer enters this worker.
#pragma once
#include <windows.h>
#include <process.h>
#include <memory>
#include <string>
#include <vector>
#include <new>

namespace AsyncPartMetadata {
enum Stage { Validate=1, OpenTemporary, WriteTemporary, CommitTemporary, ReplacePrimary,
    OpenBackup, WriteBackup, CommitBackup, ReplaceBackup, Done };
const LONGLONG Budget = 64LL*1024*1024;
__declspec(selectany) __declspec(align(8)) volatile LONGLONG g_bytes = 0;
class Service;
class Request {
public:
    ~Request() { ReleasePayload(); if (m_data!=INVALID_HANDLE_VALUE) ::CloseHandle(m_data); }
    bool Finished() const { return ::InterlockedCompareExchange(&m_finished,0,0)!=0; }
    DWORD Error() const { return Finished()?m_error:ERROR_IO_PENDING; }
    void Wait() const { while(!Finished()) ::Sleep(20); } // shutdown/reload worker only
    Stage CurrentStage() const { return static_cast<Stage>(::InterlockedCompareExchange(&m_stage,0,0)); }
    bool PrimaryCommitted() const { return Finished() && m_primary; }
    LONGLONG Modified() const { return m_modified; } // read after Finished only
    DWORD PersistedDate() const { return m_date; }
    const std::wstring& Path() const { return m_path; }
private:
    friend class Service;
    friend DWORD Persist(Request&, BOOL (WINAPI*)(HANDLE,LPCWSTR,DWORD&,LONGLONG&), BOOL (WINAPI*)(Stage,const Request&));
    Request() : m_data(INVALID_HANDLE_VALUE),m_finished(0),m_stage(Validate),m_submitted(0),m_error(ERROR_IO_PENDING),
        m_reserved(0),m_commit(false),m_preserve(false),m_primary(false),m_date(0xffffffff),m_modified(-1) {}
    void ReleasePayload() {
        std::vector<BYTE>().swap(m_payload);
        if(m_reserved) { ::InterlockedExchangeAdd64(&g_bytes,-m_reserved);m_reserved=0; }
    }
    HANDLE m_data;
    mutable volatile LONG m_finished,m_stage,m_submitted;
    DWORD m_error;
    LONGLONG m_reserved;
    bool m_commit,m_preserve,m_primary;
    DWORD m_date;
    LONGLONG m_modified;
    std::wstring m_path,m_dataPath;
    std::vector<BYTE> m_payload;
};
typedef BOOL (WINAPI *DateFunction)(HANDLE,LPCWSTR,DWORD&,LONGLONG&);
typedef BOOL (WINAPI *StageFunction)(Stage,const Request&);
inline BOOL WINAPI DefaultDate(HANDLE file,LPCWSTR,DWORD& stamp,LONGLONG& modified) {
    FILETIME ft={};
    if(!::GetFileTime(file,nullptr,nullptr,&ft)) return FALSE;
    ULARGE_INTEGER value;value.LowPart=ft.dwLowDateTime;value.HighPart=ft.dwHighDateTime;
    modified=static_cast<LONGLONG>(value.QuadPart/10000000ULL)-11644473600LL;
    stamp=static_cast<DWORD>(modified);return TRUE;
}
struct Handle {
    HANDLE value;
    explicit Handle(HANDLE h=INVALID_HANDLE_VALUE):value(h){}
    ~Handle(){if(value!=INVALID_HANDLE_VALUE)::CloseHandle(value);}
    bool Close(DWORD& error) {
        if(value==INVALID_HANDLE_VALUE)return true;
        const BOOL ok=::CloseHandle(value);value=INVALID_HANDLE_VALUE;
        if(!ok){error=::GetLastError();return false;}return true;
    }
};
inline DWORD Persist(Request& r,DateFunction date,StageFunction hook) {
    DWORD error=0;
    auto step=[&](Stage stage)->bool {
        ::InterlockedExchange(&r.m_stage,stage);
        if(hook && !hook(stage,r)){error=::GetLastError();if(!error)error=ERROR_WRITE_FAULT;return false;}
        return true;
    };
    if(!step(Validate))return error;
    Handle data(::CreateFileW(r.m_dataPath.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,
        nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
    if(data.value==INVALID_HANDLE_VALUE)return ::GetLastError();
    BY_HANDLE_FILE_INFORMATION named={},pinned={};
    if(!::GetFileInformationByHandle(data.value,&named))return ::GetLastError();
    if(named.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)return ERROR_FILE_INVALID;
    if(r.m_data!=INVALID_HANDLE_VALUE) {
        if(!::GetFileInformationByHandle(r.m_data,&pinned))return ::GetLastError();
        if((!pinned.nFileIndexLow&&!pinned.nFileIndexHigh)||pinned.dwVolumeSerialNumber!=named.dwVolumeSerialNumber
            ||pinned.nFileIndexLow!=named.nFileIndexLow||pinned.nFileIndexHigh!=named.nFileIndexHigh)return ERROR_FILE_INVALID;
    }
    // The historical serializer tolerates an unavailable timestamp as -1.
    if(!date(data.value,r.m_dataPath.c_str(),r.m_date,r.m_modified)) {r.m_date=0xffffffff;r.m_modified=-1;}
    for(unsigned i=0;i<4;++i)r.m_payload[1+i]=static_cast<BYTE>(r.m_date>>(8*i));
    const std::wstring temporary=r.m_path+L".backup",backup=r.m_path+L".bak",backupTemporary=backup+L".backup";
    auto write=[&](const std::wstring& path,Stage open,Stage writing,Stage commit)->bool {
        if(!step(open))return false;
        Handle file(::CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(file.value==INVALID_HANDLE_VALUE){error=::GetLastError();return false;}
        if(!step(writing))return false;
        size_t offset=0;
        while(offset<r.m_payload.size()) {
            const size_t remaining=r.m_payload.size()-offset;
            const DWORD count=static_cast<DWORD>(remaining>1024*1024?1024*1024:remaining);
            DWORD written=0;
            if(!::WriteFile(file.value,r.m_payload.data()+offset,count,&written,nullptr)){error=::GetLastError();return false;}
            if(!written||written>count){error=ERROR_WRITE_FAULT;return false;}offset+=written;
        }
        if(!step(commit))return false;
        if(r.m_commit&&!::FlushFileBuffers(file.value)){error=::GetLastError();return false;}
        return file.Close(error);
    };
    if(!write(temporary,OpenTemporary,WriteTemporary,CommitTemporary))return error;
    if(!step(ReplacePrimary))return error; // keep the valid .tmp for recovery if replacement fails
    if(!::MoveFileExW(temporary.c_str(),r.m_path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return ::GetLastError();
    r.m_primary=true;
    if(r.m_preserve) {
        DWORD attrs=::GetFileAttributesW(backup.c_str());
        if(attrs!=INVALID_FILE_ATTRIBUTES) {
            if(attrs&FILE_ATTRIBUTE_DIRECTORY)return ERROR_ACCESS_DENIED;
            step(Done);return error; // preserve the existing backup as requested
        }
        DWORD last=::GetLastError();if(last!=ERROR_FILE_NOT_FOUND&&last!=ERROR_PATH_NOT_FOUND)return last;
    }
    // Same immutable bytes as the committed primary, staged before replacing .bak.
    if(!write(backupTemporary,OpenBackup,WriteBackup,CommitBackup))return error;
    if(!step(ReplaceBackup))return error;
    DWORD flags=MOVEFILE_WRITE_THROUGH|(r.m_preserve?0:MOVEFILE_REPLACE_EXISTING);
    if(!::MoveFileExW(backupTemporary.c_str(),backup.c_str(),flags)) {
        DWORD last=::GetLastError();
        if(!r.m_preserve||(last!=ERROR_ALREADY_EXISTS&&last!=ERROR_FILE_EXISTS))return last;
        ::DeleteFileW(backupTemporary.c_str());
    }
    step(Done);return error;
}

class Service {
public:
    static const unsigned Capacity=32;
    explicit Service(DateFunction date=DefaultDate,StageFunction hook=nullptr):m_wake(nullptr),m_thread(nullptr),
        m_ready(false),m_stopping(false),m_head(0),m_count(0),m_outstanding(0),m_firstError(0),m_initError(0),m_date(date),m_hook(hook) {
        m_ready=::InitializeCriticalSectionAndSpinCount(&m_lock,0)!=FALSE;
        if(!m_ready){m_initError=ERROR_NOT_ENOUGH_MEMORY;return;}
        m_wake=::CreateEvent(nullptr,FALSE,FALSE,nullptr);if(!m_wake)m_initError=::GetLastError();
    }
    ~Service(){Stop();if(m_thread)::CloseHandle(m_thread);if(m_wake)::CloseHandle(m_wake);if(m_ready)::DeleteCriticalSection(&m_lock);}
    static std::shared_ptr<Request> Snapshot(HANDLE data,LPCWSTR dataPath,LPCWSTR path,const BYTE* bytes,size_t size,
            bool commit,bool preserve,DWORD& error) {
        error=0;
        if(!dataPath||!*dataPath||!path||!*path||!bytes||size<5){error=ERROR_INVALID_PARAMETER;return {};}
        if(size>static_cast<size_t>(Budget)){error=ERROR_FILE_TOO_LARGE;return {};}
        LONGLONG current=::InterlockedCompareExchange64(&g_bytes,0,0);
        for(;;) {
            if(current>Budget-static_cast<LONGLONG>(size)){error=ERROR_BUSY;return {};}
            LONGLONG observed=::InterlockedCompareExchange64(&g_bytes,current+static_cast<LONGLONG>(size),current);
            if(observed==current)break;current=observed;
        }
        std::shared_ptr<Request> r;
        try {
            r.reset(new Request);r->m_reserved=static_cast<LONGLONG>(size);
            r->m_path=path;r->m_dataPath=dataPath;r->m_payload.assign(bytes,bytes+size);
            r->m_commit=commit;r->m_preserve=preserve;
        } catch(...) {
            if(!r)::InterlockedExchangeAdd64(&g_bytes,-static_cast<LONGLONG>(size));
            error=ERROR_NOT_ENOUGH_MEMORY;return {};
        }
        if(data&&data!=INVALID_HANDLE_VALUE && !::DuplicateHandle(::GetCurrentProcess(),data,::GetCurrentProcess(),
            &r->m_data,0,FALSE,DUPLICATE_SAME_ACCESS)){error=::GetLastError();return {};}
        return r;
    }
    bool Submit(const std::shared_ptr<Request>& r,DWORD& error) {
        error=0;if(!r||r->Finished()){error=ERROR_INVALID_PARAMETER;return false;}
        if(m_initError){error=m_initError;return false;}
        Guard lock(m_lock);
        if(m_stopping){error=ERROR_SHUTDOWN_IN_PROGRESS;return false;}
        if(m_outstanding==Capacity){error=ERROR_BUSY;return false;}
        if(!m_thread){m_thread=reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,Thread,this,0,nullptr));
            if(!m_thread){error=ERROR_NOT_ENOUGH_MEMORY;return false;}}
        if(::InterlockedCompareExchange(&r->m_submitted,1,0)!=0){error=ERROR_BUSY;return false;}
        m_jobs[(m_head+m_count)%Capacity]=r;++m_count;++m_outstanding;::SetEvent(m_wake);return true;
    }
    DWORD Stop() {
        if(!m_ready)return m_initError;
        HANDLE thread;
        {Guard lock(m_lock);m_stopping=true;thread=m_thread;if(m_wake)::SetEvent(m_wake);}
        if(thread)::WaitForSingleObject(thread,INFINITE);return m_firstError;
    }
private:
    struct Guard {CRITICAL_SECTION& cs;explicit Guard(CRITICAL_SECTION& value):cs(value){::EnterCriticalSection(&cs);}~Guard(){::LeaveCriticalSection(&cs);}};
    static unsigned __stdcall Thread(void* p){::SetThreadPriority(::GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);return static_cast<Service*>(p)->Run();}
    unsigned Run() {
        for(;;){::WaitForSingleObject(m_wake,INFINITE);
            for(;;){std::shared_ptr<Request> r;
                {Guard lock(m_lock);if(!m_count){if(m_stopping)return 0;break;}r.swap(m_jobs[m_head]);m_head=(m_head+1)%Capacity;--m_count;}
                DWORD error=0;try{error=Persist(*r,m_date,m_hook);}catch(...){error=ERROR_UNHANDLED_EXCEPTION;}
                if(r->m_data!=INVALID_HANDLE_VALUE){::CloseHandle(r->m_data);r->m_data=INVALID_HANDLE_VALUE;}
                r->ReleasePayload();r->m_error=error;::InterlockedExchange(&r->m_finished,1);
                {Guard lock(m_lock);if(error&&!m_firstError)m_firstError=error;--m_outstanding;}
            }
        }
    }
    Service(const Service&)=delete;Service& operator=(const Service&)=delete;
    CRITICAL_SECTION m_lock;HANDLE m_wake,m_thread;bool m_ready,m_stopping;
    unsigned m_head,m_count,m_outstanding;DWORD m_firstError,m_initError;DateFunction m_date;StageFunction m_hook;
    std::shared_ptr<Request> m_jobs[Capacity];
};
}
