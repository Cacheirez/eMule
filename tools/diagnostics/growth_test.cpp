// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../srchybrid/AsyncFileSync.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <stdexcept>

static HANDLE entered, released;
static volatile LONG failure, workerId;
static void check(bool result, const char* name) {
    printf("%s %s\n", result ? "PASS" : "FAIL", name); fflush(stdout);
    if (!result) exit(1);
}
static BOOL WINAPI controlledGrow(HANDLE file, LPCWSTR path, ULONGLONG minimum) {
    ::InterlockedExchange(&workerId, static_cast<LONG>(::GetCurrentThreadId()));
    ::SetEvent(entered);
    if (::WaitForSingleObject(released, 5000) != WAIT_OBJECT_0) {
        ::SetLastError(ERROR_TIMEOUT); return FALSE;
    }
    if (failure) { ::SetLastError(static_cast<DWORD>(failure)); return FALSE; }
    return FileGrowth::GrowOnly(file, path, minimum);
}
static void finished(const std::shared_ptr<AsyncFileSync::Request>& request) {
    const DWORD start = ::GetTickCount();
    while (!request->Finished() && ::GetTickCount()-start < 5000) ::Sleep(1);
    check(request->Finished(), "worker-finishes-within-test-deadline");
}
static ULONGLONG length(HANDLE file) {
    LARGE_INTEGER size = {};
    check(::GetFileSizeEx(file, &size) != FALSE, "query-size");
    return static_cast<ULONGLONG>(size.QuadPart);
}
static unsigned __stdcall unblock(void*) {
    ::Sleep(100); ::SetEvent(released); return 0;
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 2;
    const std::wstring path = argv[1], wrong = path + L".different", renamed = path + L".renamed";
    ::DeleteFileW(path.c_str()); ::DeleteFileW(wrong.c_str()); ::DeleteFileW(renamed.c_str());
    HANDLE owner = ::CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(owner != INVALID_HANDLE_VALUE, "ordinary-owner-handle-denies-delete");
    std::vector<BYTE> prefix(16384, 0x5a);
    DWORD done = 0;
    check(::WriteFile(owner, prefix.data(), static_cast<DWORD>(prefix.size()), &done, nullptr)
        && done == prefix.size(), "original-prefix-written");
    LARGE_INTEGER position; position.QuadPart = 123;
    check(::SetFilePointerEx(owner, position, nullptr, FILE_BEGIN) != FALSE, "owner-position-set");
    entered = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
    released = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
    check(entered && released, "controlled-growth-events");
    AsyncFileSync::Service service(::FlushFileBuffers, controlledGrow);
    DWORD error = 0;
    std::shared_ptr<AsyncFileSync::Request> request;
    check(service.SubmitGrowth(owner, path.c_str(), 65536, request, error), "submit-growth-without-waiting-for-disk");
    check(::WaitForSingleObject(entered, 5000) == WAIT_OBJECT_0, "worker-entered-growth");
    check(!request->Finished() && static_cast<DWORD>(workerId) != ::GetCurrentThreadId(), "growth-blocked-on-different-thread");
    check(length(owner) == prefix.size(), "blocked-growth-has-not-changed-length");

    // Older, already-sized data can still use the real IOCP path during growth.
    HANDLE io = ::CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
    check(io != INVALID_HANDLE_VALUE, "open-independent-overlapped-handle");
    HANDLE port = ::CreateIoCompletionPort(io, nullptr, 7, 1);
    check(port != nullptr, "real-iocp-port");
    OVERLAPPED ov = {}; ov.Offset = 2048;
    BYTE update[128]; memset(update, 0xa5, sizeof update);
    BOOL ok = ::WriteFile(io, update, sizeof update, nullptr, &ov);
    check(ok || ::GetLastError() == ERROR_IO_PENDING, "submit-existing-prefix-write-during-growth");
    ::SetEvent(released); // let real growth run with the prefix completion still unretired
    ULONG_PTR key = 0; OVERLAPPED* complete = nullptr;
    check(::GetQueuedCompletionStatus(port, &done, &key, &complete, 5000)
        && done == sizeof update && complete == &ov && key == 7, "existing-prefix-write-and-growth-retire-independently");
    finished(request);
    check(request->Error() == 0 && length(owner) == 65536, "growth-success-before-uncovered-buffers-are-admitted");
    LARGE_INTEGER zero = {}, current = {};
    check(::SetFilePointerEx(owner, zero, &current, FILE_CURRENT) && current.QuadPart == 123,
        "growth-does-not-touch-owner-file-position");
    check(FileGrowth::GrowOnly(owner, path.c_str(), 32768) && length(owner) == 65536,
        "older-growth-target-never-truncates");

    HANDLE other = ::CreateFileW(wrong.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(other != INVALID_HANDLE_VALUE, "different-file-created");
    check(!FileGrowth::GrowOnly(owner, wrong.c_str(), 131072) && ::GetLastError() == ERROR_FILE_INVALID,
        "reopened-file-identity-mismatch-rejected");
    check(length(other) == 0 && length(owner) == 65536, "identity-error-modifies-neither-file");
    ::CloseHandle(other);
    check(!service.SubmitGrowth(owner, L"", 65536, request, error) && error == ERROR_INVALID_PARAMETER,
        "invalid-growth-description-rejected");

    request.reset(); ::ResetEvent(entered); ::ResetEvent(released);
    ::InterlockedExchange(&failure, ERROR_DISK_FULL);
    check(service.SubmitGrowth(owner, path.c_str(), 131072, request, error), "submit-injected-disk-full");
    check(::WaitForSingleObject(entered, 5000) == WAIT_OBJECT_0, "disk-full-worker-entered");
    ::SetEvent(released); finished(request);
    check(request->Error() == ERROR_DISK_FULL && length(owner) == 65536,
        "disk-full-preserved-without-marking-unwritten-data-successful");
    // Explicit owner retry uses the same primitive after the injected fault clears.
    request.reset(); ::InterlockedExchange(&failure, 0);
    check(service.SubmitGrowth(owner, path.c_str(), 98304, request, error), "owner-explicit-retry");
    finished(request);
    check(request->Error() == 0 && length(owner) == 98304, "retry-grows-safely");

    request.reset(); ::ResetEvent(entered); ::ResetEvent(released);
    check(service.SubmitGrowth(owner, path.c_str(), 131072, request, error), "submit-before-owner-destruction-and-shutdown");
    check(::WaitForSingleObject(entered, 5000) == WAIT_OBJECT_0, "final-growth-started");
    ::CloseHandle(io); ::CloseHandle(port); ::CloseHandle(owner);
    check(!::MoveFileW(path.c_str(), renamed.c_str()) && ::GetLastError() == ERROR_SHARING_VIOLATION,
        "pinned-request-requires-deferring-cancellation");
    HANDLE helper = reinterpret_cast<HANDLE>(::_beginthreadex(nullptr, 0, unblock, nullptr, 0, nullptr));
    check(helper != nullptr, "shutdown-release-helper");
    check(service.Stop() == ERROR_DISK_FULL, "shutdown-drains-growth-and-retains-earlier-error");
    ::WaitForSingleObject(helper, INFINITE); ::CloseHandle(helper);
    check(request->Finished() && request->Error() == 0, "accepted-growth-survives-owner-close");
    request.reset();
    check(!service.SubmitGrowth(INVALID_HANDLE_VALUE, path.c_str(), 1, request, error), "invalid-handle-rejected");
    check(::MoveFileW(path.c_str(), renamed.c_str()) != FALSE, "rename-succeeds-after-background-drain");

    HANDLE read = ::CreateFileW(renamed.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    check(read != INVALID_HANDLE_VALUE && length(read) == 131072, "final-size-exact");
    std::vector<BYTE> contents(131072);
    check(::ReadFile(read, contents.data(), static_cast<DWORD>(contents.size()), &done, nullptr)
        && done == contents.size(), "read-final-contents");
    bool intact = true;
    for (size_t i = 0; i < contents.size(); ++i) {
        const BYTE expected = i >= 2048 && i < 2176 ? 0xa5 : i < prefix.size() ? 0x5a : 0;
        if (contents[i] != expected) { intact = false; break; }
    }
    check(intact, "prefix-concurrent-write-and-zero-extension-intact");
    ::CloseHandle(read); ::CloseHandle(entered); ::CloseHandle(released);
    ::DeleteFileW(renamed.c_str()); ::DeleteFileW(wrong.c_str());
    puts("PASS asynchronous grow-only handoff; synthetic files only");
    return 0;
}
