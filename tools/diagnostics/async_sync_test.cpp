// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../srchybrid/AsyncFileSync.h"
#include "../../srchybrid/DownloadWriteBudget.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdexcept>
#include <string>
static HANDLE entered, releaseFlush;
static volatile LONG calls, failCode;
static bool throwError;
static void check(bool result, const char* name) {
    printf("%s %s\n", result ? "PASS" : "FAIL", name); fflush(stdout);
    if (!result) exit(1);
}
static BOOL WINAPI controlledFlush(HANDLE file) {
    ::InterlockedIncrement(&calls);
    ::SetEvent(entered);
    if (::WaitForSingleObject(releaseFlush, 5000) != WAIT_OBJECT_0) {
        ::SetLastError(ERROR_TIMEOUT); return FALSE;
    }
    if (throwError) throw std::runtime_error("synthetic failure");
    if (failCode) { ::SetLastError(static_cast<DWORD>(failCode)); return FALSE; }
    return ::FlushFileBuffers(file);
}
static void finished(const std::shared_ptr<AsyncFileSync::Request>& request) {
    DWORD start = ::GetTickCount();
    while (!request->Finished() && ::GetTickCount() - start < 5000) ::Sleep(1);
    check(request->Finished(), "worker-completed-within-test-deadline");
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 2;
    {
        using namespace DownloadWriteBudget;
        check(Bytes() == 0 && !Paused(), "write-budget-initially-open-without-recorder");
        ::SetLastError(0x5a5a);
        Track(HighWater);
        const bool paused = Paused();
        const DWORD error = ::GetLastError();
        check(paused && error == 0x5a5a, "write-budget-pauses-at-128-MiB-preserving-last-error");
        Track(-1);
        check(Paused(), "write-budget-hysteresis-prevents-receive-chatter");
        Track(-(HighWater - LowWater - 1));
        check(Bytes() == LowWater && !Paused(), "write-budget-resumes-at-64-MiB");
        Track(-LowWater);
        check(Bytes() == 0 && !Paused(), "write-budget-returns-to-zero");
    }
    {
        unsigned next = 0, budget = 32;
        bool pending[80] = {};
        auto submit = [&](unsigned i) {
            if (pending[i] || !budget) return false;
            pending[i] = true; --budget; return true;
        };
        AsyncFileSync::ScheduleRound(80, next, submit);
        check(next == 32 && !budget, "bounded-admission-cursor-follows-last-accepted-file");
        pending[0] = false; budget = 1;
        AsyncFileSync::ScheduleRound(80, next, submit);
        check(pending[32] && !pending[0] && next == 33, "slow-queue-does-not-starve-file-33");
        pending[1] = false; budget = 1;
        AsyncFileSync::ScheduleRound(80, next, submit);
        check(pending[33] && !pending[1] && next == 34, "older-files-cannot-steal-the-next-admission-slot");
    }
    entered = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
    releaseFlush = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
    check(entered && releaseFlush, "test-events");
    HANDLE file = ::CreateFileW(argv[1], GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, nullptr);
    check(file != INVALID_HANDLE_VALUE, "new-synthetic-overlapped-file");
    const char payload[] = "already completed prefix";
    OVERLAPPED write = {};
    write.hEvent = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
    DWORD written = 0;
    const BOOL started = ::WriteFile(file, payload, sizeof(payload), nullptr, &write);
    check(started || ::GetLastError() == ERROR_IO_PENDING, "submit-real-overlapped-write");
    check(::GetOverlappedResult(file, &write, &written, TRUE) && written == sizeof(payload), "complete-prefix-before-sync");
    ::CloseHandle(write.hEvent);
    HANDLE writer = file;
    file = ::CreateFileW(argv[1], GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(file != INVALID_HANDLE_VALUE, "separate-ordinary-data-handle-not-an-iocp-handle");
    LARGE_INTEGER offset = {}; offset.QuadPart = 3;
    check(::SetFilePointerEx(file, offset, nullptr, FILE_BEGIN) != FALSE, "set-owner-file-position");
    {
        AsyncFileSync::Service service(controlledFlush);
        AsyncFileSync::Periodic periodic;
        DWORD dirty = 100, error = 0;
        check(!periodic.Start(service, file, dirty, 31099, error) && dirty == 100, "31-second-deadline-preserved");
        check(periodic.Start(service, file, dirty, 31100, error) && dirty == 0, "completed-prefix-handed-off");
        check(::WaitForSingleObject(entered, 5000) == WAIT_OBJECT_0, "worker-is-blocked-in-flush");
        dirty = 200;
        check(periodic.Poll(dirty) == 0 && dirty == 200 && periodic.Pending() && periodic.Busy(), "later-writes-stay-dirty-while-worker-blocked");
        std::shared_ptr<AsyncFileSync::Request> requests[AsyncFileSync::Service::Capacity - 1];
        for (auto& request : requests) check(service.Submit(file, request, error), "bounded-queue-slot");
        AsyncFileSync::Periodic deferred;
        DWORD deferredDirty = 300;
        check(!deferred.Start(service, file, deferredDirty, 31300, error)
            && error == ERROR_BUSY && deferredDirty == 300, "saturation-defers-without-losing-dirty-prefix");
        // The submitting thread reaches here while the disk callback is blocked.
        check(calls == 1, "one-worker-no-parallel-flush-storm");
        ::SetEvent(releaseFlush);
        for (auto& request : requests) finished(request);
        check(periodic.Poll(dirty) == 0 && dirty == 200 && !periodic.Pending(), "success-does-not-clear-newer-writes");
        check(deferred.Start(service, file, deferredDirty, 31301, error), "deferred-request-immediately-retries-after-capacity-returns");
        check(service.Stop() == 0 && !deferred.Busy() && deferred.Wait() == 0, "shutdown-drains-all-accepted-work");
        check(deferred.Poll(deferredDirty) == 0 && deferredDirty == 0, "deferred-prefix-synchronised");
        std::shared_ptr<AsyncFileSync::Request> rejected;
        check(!service.Submit(file, rejected, error) && error == ERROR_SHUTDOWN_IN_PROGRESS, "shutdown-rejects-new-work");
        check(!service.Submit(INVALID_HANDLE_VALUE, rejected, error) && error == ERROR_INVALID_HANDLE, "invalid-handle-not-a-process-pseudo-handle");
    }
    {
        AsyncFileSync::Service service(controlledFlush);
        AsyncFileSync::Periodic periodic;
        DWORD dirty = 100, error = 0;
        ::InterlockedExchange(&failCode, ERROR_DISK_FULL);
        check(periodic.Start(service, file, dirty, 31100, error), "schedule-synthetic-disk-full");
        dirty = 200;
        check(service.Stop() == ERROR_DISK_FULL, "shutdown-reports-real-flush-error");
        check(periodic.Wait() == ERROR_DISK_FULL, "completion-wait-propagates-flush-failure");
        check(service.TakeError() == ERROR_DISK_FULL && service.TakeError() == 0
            && service.Stop() == ERROR_DISK_FULL, "owner-thread-error-handoff-retains-shutdown-history");
        check(periodic.Poll(dirty) == ERROR_DISK_FULL && dirty == 100, "failure-restores-oldest-dirty-prefix");
        ::InterlockedExchange(&failCode, 0);
    }
    const std::wstring completed = std::wstring(argv[1]) + L".complete";
    {
        AsyncFileSync::Service service(controlledFlush);
        AsyncFileSync::Periodic periodic;
        DWORD dirty = 0xfffff000u, error = 0;
        // Independent expected post-wrap tick: 31000 - 4096 = 26904.
        check(periodic.Start(service, file, dirty, 26904u, error), "timer-wraparound");
        check(service.Stop() == 0 && periodic.Poll(dirty) == 0, "wraparound-request-completes");
    }
    {
        AsyncFileSync::Service service(controlledFlush);
        std::shared_ptr<AsyncFileSync::Request> request;
        DWORD error = 0;
        throwError = true;
        check(service.Submit(file, request, error), "schedule-synthetic-exception");
        check(service.Stop() == ERROR_UNHANDLED_EXCEPTION && request->Error() == ERROR_UNHANDLED_EXCEPTION, "callback-exception-retains-failure");
        throwError = false;
    }
    {
        ::ResetEvent(entered); ::ResetEvent(releaseFlush);
        LARGE_INTEGER zero = {}, position = {};
        check(::SetFilePointerEx(file, zero, &position, FILE_CURRENT) && position.QuadPart == 3, "flush-does-not-change-owner-file-position");
        AsyncFileSync::Service service(controlledFlush);
        std::shared_ptr<AsyncFileSync::Request> request;
        DWORD error = 0;
        check(service.Submit(file, request, error), "schedule-before-owner-destruction");
        check(::WaitForSingleObject(entered, 5000) == WAIT_OBJECT_0, "pending-job-owns-duplicate");
        request.reset();
        ::CloseHandle(file); file = INVALID_HANDLE_VALUE;
        ::CloseHandle(writer);
        check(!::MoveFileExW(argv[1], completed.c_str(), 0) && ::GetLastError() == ERROR_SHARING_VIOLATION,
            "ordinary-handle-requires-deferring-rename-and-delete-until-sync-finishes");
        ::SetEvent(releaseFlush);
        check(service.Stop() == 0, "owner-and-original-handle-can-disappear-safely");
    }
    check(::MoveFileExW(argv[1], completed.c_str(), MOVEFILE_WRITE_THROUGH) != FALSE, "completion-rename-succeeds-after-background-drain");
    HANDLE read = ::CreateFileW(completed.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    char content[sizeof(payload)] = {}; DWORD count = 0;
    check(read != INVALID_HANDLE_VALUE && ::ReadFile(read, content, sizeof(content), &count, nullptr)
        && count == sizeof(payload) && !memcmp(payload, content, count), "real-prefix-content-intact");
    ::CloseHandle(read); ::CloseHandle(entered); ::CloseHandle(releaseFlush);
    puts("PASS async periodic synchronisation; synthetic files only");
    return 0;
}
