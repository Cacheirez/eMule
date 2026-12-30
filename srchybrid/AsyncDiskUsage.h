// SPDX-License-Identifier: GPL-2.0-or-later
// Informational snapshots only. No owner pointer or file handle leaves the GUI.
#pragma once
#include <windows.h>
#include <process.h>
#include <memory>
#include <string>
#include <new>

namespace AsyncDiskUsage {
inline DWORD WINAPI Query(LPCWSTR path, ULONGLONG& bytes) {
    ::SetLastError(NO_ERROR);
    DWORD high=0; const DWORD low=::GetCompressedFileSizeW(path,&high);
    const DWORD error=::GetLastError();
    if(low==INVALID_FILE_SIZE && error!=NO_ERROR)return error;
    bytes=(static_cast<ULONGLONG>(high)<<32)|low;return 0;
}
class Service;
class Request {
public:
    bool Finished() const{return ::InterlockedCompareExchange(&m_done,0,0)!=0;}
    void Cancel(){::InterlockedExchange(&m_cancelled,1);}
    DWORD Error() const{return Finished()?m_error:ERROR_IO_PENDING;}
    ULONGLONG Bytes() const{return m_bytes;} // only after Finished
private:
    friend class Service;
    explicit Request(LPCWSTR path):m_path(path),m_done(0),m_cancelled(0),m_error(ERROR_IO_PENDING),m_bytes(0){}
    std::wstring m_path; mutable volatile LONG m_done;volatile LONG m_cancelled;
    DWORD m_error;ULONGLONG m_bytes;
};
class Service {
public:
    typedef DWORD (WINAPI *QueryFunction)(LPCWSTR,ULONGLONG&);
    static const unsigned Capacity=32;
    explicit Service(QueryFunction query=Query):m_wake(nullptr),m_thread(nullptr),m_ready(false),m_stopping(false),m_head(0),m_count(0),m_outstanding(0),m_query(query){
        m_ready=::InitializeCriticalSectionAndSpinCount(&m_lock,0)!=FALSE;
        if(m_ready)m_wake=::CreateEvent(nullptr,FALSE,FALSE,nullptr);
    }
    ~Service(){Stop();if(m_thread)::CloseHandle(m_thread);if(m_wake)::CloseHandle(m_wake);if(m_ready)::DeleteCriticalSection(&m_lock);}
    bool Submit(LPCWSTR path,std::shared_ptr<Request>& result,DWORD& error){
        error=0;
        if(!path||!*path){error=ERROR_INVALID_PARAMETER;return false;}
        if(!m_ready||!m_wake){error=ERROR_NOT_ENOUGH_MEMORY;return false;}
        Guard lock(m_lock);
        if(m_stopping){error=ERROR_SHUTDOWN_IN_PROGRESS;return false;}
        if(result||m_outstanding==Capacity){error=ERROR_BUSY;return false;}
        std::shared_ptr<Request> request;
        try{request.reset(new Request(path));}catch(...){error=ERROR_NOT_ENOUGH_MEMORY;return false;}
        if(!m_thread){m_thread=reinterpret_cast<HANDLE>(::_beginthreadex(nullptr,0,Entry,this,0,nullptr));if(!m_thread){error=ERROR_NOT_ENOUGH_MEMORY;return false;}::SetThreadPriority(m_thread,THREAD_PRIORITY_BELOW_NORMAL);}
        m_jobs[(m_head+m_count)%Capacity]=request;++m_count;++m_outstanding;result=request;::SetEvent(m_wake);return true;
    }
    void Stop(){
        if(!m_ready)return;
        {Guard lock(m_lock);m_stopping=true;if(m_wake)::SetEvent(m_wake);}
        if(m_thread)::WaitForSingleObject(m_thread,INFINITE); // explicit shutdown barrier
    }
private:
    struct Guard{CRITICAL_SECTION& cs;explicit Guard(CRITICAL_SECTION& value):cs(value){::EnterCriticalSection(&cs);}~Guard(){::LeaveCriticalSection(&cs);}};
    static unsigned __stdcall Entry(void* self){return static_cast<Service*>(self)->Run();}
    unsigned Run(){
        for(;;){::WaitForSingleObject(m_wake,INFINITE);
            for(;;){std::shared_ptr<Request> r;bool stopping;
                {Guard lock(m_lock);if(!m_count){if(m_stopping)return 0;break;}r.swap(m_jobs[m_head]);m_head=(m_head+1)%Capacity;--m_count;stopping=m_stopping;}
                DWORD error=ERROR_OPERATION_ABORTED;
                if(!stopping&&!::InterlockedCompareExchange(&r->m_cancelled,0,0)){
                    try{error=m_query(r->m_path.c_str(),r->m_bytes);}catch(...){error=ERROR_UNHANDLED_EXCEPTION;}
                }
                // Query has returned, including all of its closes, before publication.
                r->m_error=error;::InterlockedExchange(&r->m_done,1);
                {Guard lock(m_lock);--m_outstanding;}
            }
        }
    }
    Service(const Service&)=delete;Service& operator=(const Service&)=delete;
    CRITICAL_SECTION m_lock;HANDLE m_wake,m_thread;bool m_ready,m_stopping;
    unsigned m_head,m_count,m_outstanding;QueryFunction m_query;std::shared_ptr<Request> m_jobs[Capacity];
};
// Owner-thread cache; expiry, errors and renaming never turn unknown into zero.
class Snapshot {
public:
    Snapshot():m_attempted(false),m_known(false),m_tick(0),m_size(0){}
    ~Snapshot(){Cancel();}
    void Cancel(){if(m_request)m_request->Cancel();m_request.reset();m_known=false;}
    bool Get(Service& service,LPCWSTR path,DWORD now,ULONGLONG& bytes,DWORD& error){
        error=0;
        if(m_path!=path){Cancel();m_path=path;m_attempted=false;}
        if(m_request&&m_request->Finished()){
            error=m_request->Error();m_known=error==0;if(m_known)m_size=m_request->Bytes();m_request.reset();
        }
        const bool expired=!m_attempted||static_cast<DWORD>(now-m_tick)>=30000;
        if(!m_request&&expired){
            m_known=false;DWORD admission=0;
            if(service.Submit(path,m_request,admission)){m_attempted=true;m_tick=now;}
            else if(admission!=ERROR_BUSY){error=admission;m_attempted=true;m_tick=now;}
        }
        if(m_known){bytes=m_size;return true;}return false;
    }
private:
    Snapshot(const Snapshot&)=delete;Snapshot& operator=(const Snapshot&)=delete;
    std::wstring m_path;std::shared_ptr<Request> m_request;bool m_attempted,m_known;DWORD m_tick;ULONGLONG m_size;
};
// Budget only, never an informational allocation snapshot. Missing/failed extent
// is charged in full. Special files may still allocate for buffered writes.
inline ULONGLONG RequiredSpace(ULONGLONG total,ULONGLONG extentNeed,bool normal,ULONGLONG completed,ULONGLONG buffered){
    if(normal)return extentNeed;
    const ULONGLONG missing=completed<total?total-completed:0;
    return buffered>=total-missing?total:missing+buffered;
}
}
