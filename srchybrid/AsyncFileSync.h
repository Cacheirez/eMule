// SPDX-License-Identifier: GPL-2.0-or-later
// Periodic durability of already completed writes. No CPartFile pointer crosses
// the thread boundary. IOCP keeps submitting/retiring writes independently.
#pragma once
#include <windows.h>
#include <process.h>
#include <memory>
#include <new>
#include <string>
#include "FileGrowth.h"
#include "FileExtent.h"

namespace AsyncFileSync {
// Move the admission cursor only when a request is accepted. A slow full queue
// must not always favour the first files in the download priority list.
template<class TryFile>
void ScheduleRound(unsigned count, unsigned& next, TryFile tryFile) {
    if (!count) { next = 0; return; }
    const unsigned start = next % count;
    for (unsigned offset = 0; offset < count; ++offset) {
        const unsigned index = (start + offset) % count;
        if (tryFile(index)) next = (index + 1) % count;
    }
}
class Service;
class Request {
public:
    ~Request() { if (m_file != INVALID_HANDLE_VALUE) ::CloseHandle(m_file); }
    bool Finished() const { return ::InterlockedCompareExchange(&m_finished, 0, 0) != 0; }
    DWORD Error() const { return Finished() ? m_error : ERROR_IO_PENDING; }
    const FileExtent::Result& ExtentResult() const { return m_extentResult; } // after Finished
    DWORD Wait() const {
        // Completion worker only. No extra retained event handle per file.
        while (!Finished()) ::Sleep(50);
        return m_error;
    }
private:
    friend class Service;
    Request() : m_file(INVALID_HANDLE_VALUE), m_finished(0), m_error(ERROR_IO_PENDING), m_minimum(0), m_extentPlan{}, m_extentResult{} {}
    Request(const Request&) = delete;
    Request& operator=(const Request&) = delete;
    HANDLE m_file;
    mutable volatile LONG m_finished;
    DWORD m_error;
    ULONGLONG m_minimum;
    std::wstring m_path;
    FileExtent::Plan m_extentPlan;
    FileExtent::Result m_extentResult;
};

class Service {
public:
    typedef BOOL (WINAPI *FlushFunction)(HANDLE);
    typedef BOOL (WINAPI *GrowFunction)(HANDLE, LPCWSTR, ULONGLONG);
    typedef BOOL (WINAPI *ExtentFunction)(HANDLE, LPCWSTR, const FileExtent::Plan&, FileExtent::Result&);
    static const unsigned Capacity = 32; // includes the running request
    explicit Service(FlushFunction flush = ::FlushFileBuffers, GrowFunction grow = FileGrowth::GrowOnly, ExtentFunction extent = FileExtent::Apply)
        : m_wake(nullptr), m_thread(nullptr), m_lockReady(false), m_stopping(false),
          m_head(0), m_count(0), m_outstanding(0), m_firstError(0), m_unreportedError(0), m_initError(0),
          m_flush(flush), m_grow(grow), m_extent(extent)
    {
        m_lockReady = ::InitializeCriticalSectionAndSpinCount(&m_lock, 0) != FALSE;
        if (!m_lockReady) { m_initError = ERROR_NOT_ENOUGH_MEMORY; return; }
        m_wake = ::CreateEvent(nullptr, FALSE, FALSE, nullptr);
        if (!m_wake) m_initError = ::GetLastError();
    }
    ~Service() {
        Stop();
        if (m_thread) ::CloseHandle(m_thread);
        if (m_wake) ::CloseHandle(m_wake);
        if (m_lockReady) ::DeleteCriticalSection(&m_lock);
    }
    // Producer does not wait for disk. A saturated queue leaves the owner dirty.
    bool Submit(HANDLE file, std::shared_ptr<Request>& result, DWORD& error) {
        return SubmitOperation(file, nullptr, 0, result, error);
    }
    bool SubmitGrowth(HANDLE file, LPCWSTR path, ULONGLONG minimum,
            std::shared_ptr<Request>& result, DWORD& error) {
        if (!path || !*path || !minimum || minimum > 0x7fffffffffffffffULL) {
            error = ERROR_INVALID_PARAMETER; return false;
        }
        return SubmitOperation(file, path, minimum, result, error);
    }
    bool SubmitExtent(HANDLE file,LPCWSTR path,const FileExtent::Plan& plan,
            std::shared_ptr<Request>& result,DWORD& error) {
        if(!path||!*path||!plan.Valid()){error=ERROR_INVALID_PARAMETER;return false;}
        return SubmitOperation(file,path,0,result,error,&plan);
    }
private:
    bool SubmitOperation(HANDLE file, LPCWSTR path, ULONGLONG minimum,
            std::shared_ptr<Request>& result, DWORD& error, const FileExtent::Plan* extent = nullptr) {
        error = 0;
        if (!file || file == INVALID_HANDLE_VALUE) { error = ERROR_INVALID_HANDLE; return false; }
        if (m_initError) { error = m_initError; return false; }
        Guard lock(m_lock);
        if (m_stopping) { error = ERROR_SHUTDOWN_IN_PROGRESS; return false; }
        if (result || m_outstanding == Capacity) { error = ERROR_BUSY; return false; }
        std::shared_ptr<Request> request;
        try {
            request.reset(new Request);
            if (path) request->m_path = path;
            request->m_minimum = minimum;
            if(extent)request->m_extentPlan=*extent;
        }
        catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; return false; }
        if (!::DuplicateHandle(::GetCurrentProcess(), file, ::GetCurrentProcess(),
                &request->m_file, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
            error = ::GetLastError(); return false;
        }
        if (!m_thread) {
            m_thread = reinterpret_cast<HANDLE>(::_beginthreadex(nullptr, 0, ThreadProc, this, 0, nullptr));
            if (!m_thread) { error = ERROR_NOT_ENOUGH_MEMORY; return false; }
        }
        m_jobs[(m_head + m_count) % Capacity] = request;
        ++m_count; ++m_outstanding;
        result = request;
        ::SetEvent(m_wake); // owned event stays open until the worker has joined
        return true;
    }
public:
    // Only application shutdown waits. Never terminate a thread doing disk I/O.
    DWORD Stop() {
        if (!m_lockReady) return m_initError;
        HANDLE thread;
        {
            Guard lock(m_lock);
            m_stopping = true;
            thread = m_thread;
            if (m_wake) ::SetEvent(m_wake);
        }
        if (thread) ::WaitForSingleObject(thread, INFINITE);
        return m_firstError;
    }
    DWORD TakeError() {
        if (!m_lockReady) return 0;
        Guard lock(m_lock);
        const DWORD error = m_unreportedError;
        m_unreportedError = 0;
        return error;
    }
private:
    Service(const Service&) = delete;
    Service& operator=(const Service&) = delete;
    struct Guard {
        explicit Guard(CRITICAL_SECTION& cs) : m_cs(cs) { ::EnterCriticalSection(&m_cs); }
        ~Guard() { ::LeaveCriticalSection(&m_cs); }
        CRITICAL_SECTION& m_cs;
    };
    static unsigned __stdcall ThreadProc(void* context) {
        ::SetThreadPriority(::GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        return static_cast<Service*>(context)->Run();
    }
    unsigned Run() {
        for (;;) {
            ::WaitForSingleObject(m_wake, INFINITE);
            for (;;) {
                std::shared_ptr<Request> request;
                {
                    Guard lock(m_lock);
                    if (!m_count) {
                        if (m_stopping) return 0;
                        break;
                    }
                    request.swap(m_jobs[m_head]);
                    m_head = (m_head + 1) % Capacity;
                    --m_count;
                }
                DWORD error = 0;
                try {
                    const BOOL success = request->m_extentPlan.maximum
                        ? m_extent(request->m_file,request->m_path.c_str(),request->m_extentPlan,request->m_extentResult)
                        : request->m_minimum
                        ? m_grow(request->m_file, request->m_path.c_str(), request->m_minimum)
                        : m_flush(request->m_file);
                    if (!success) {
                        error = ::GetLastError();
                        if (!error) error = ERROR_WRITE_FAULT;
                    } else if (request->m_extentPlan.maximum &&
                        (request->m_extentResult.length < request->m_extentPlan.minimum
                        || request->m_extentResult.length < request->m_extentPlan.floor
                        || (request->m_extentPlan.mayTrim && request->m_extentResult.length > request->m_extentPlan.maximum))) {
                        error = ERROR_FILE_INVALID; // never publish an unconfirmed extent
                    }
                } catch (...) { error = ERROR_UNHANDLED_EXCEPTION; }
                ::CloseHandle(request->m_file);
                request->m_file = INVALID_HANDLE_VALUE;
                request->m_error = error;
                ::InterlockedExchange(&request->m_finished, 1);
                {
                    Guard lock(m_lock);
                    if (error && !m_firstError) m_firstError = error;
                    if (error && !m_unreportedError) m_unreportedError = error;
                    --m_outstanding;
                }
            }
        }
    }
    CRITICAL_SECTION m_lock;
    HANDLE m_wake, m_thread;
    bool m_lockReady, m_stopping;
    unsigned m_head, m_count, m_outstanding;
    DWORD m_firstError, m_unreportedError, m_initError;
    FlushFunction m_flush;
    GrowFunction m_grow;
    ExtentFunction m_extent;
    std::shared_ptr<Request> m_jobs[Capacity];
};

// Owner-thread state: a pending request covers the dirty prefix handed off to
// it. Later completed writes start a new dirty interval and survive its success.
class Periodic {
public:
    Periodic() : m_mark(0) {}
    DWORD Poll(DWORD& dirty) {
        if (!m_request || !m_request->Finished()) return 0;
        const DWORD error = m_request->Error();
        if (error) dirty = m_mark; // restore the oldest unsynchronised interval
        m_request.reset(); m_mark = 0;
        return error;
    }
    bool Start(Service& service, HANDLE file, DWORD& dirty, DWORD now, DWORD& error) {
        error = 0;
        if (m_request || !dirty || static_cast<DWORD>(now - dirty) < 31000) return false;
        if (!service.Submit(file, m_request, error)) return false;
        m_mark = dirty;
        dirty = 0; // logical dirty prefix is now owned by m_request, not discarded
        return true;
    }
    bool Pending() const { return static_cast<bool>(m_request); }
    bool Busy() const { return m_request && !m_request->Finished(); }
    DWORD Wait() const {
        const auto request = m_request;
        return request ? request->Wait() : 0;
    }
private:
    std::shared_ptr<Request> m_request;
    DWORD m_mark;
};
}
