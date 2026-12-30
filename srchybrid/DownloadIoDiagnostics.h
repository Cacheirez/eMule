// SPDX-License-Identifier: GPL-2.0-or-later
// Opt-in, bounded flight recorder. Read only from a stopped process/full dump.
#pragma once
#include <windows.h>
#include "DownloadWriteBudget.h"

namespace DownloadIoDiagnostics {
enum Kind {
    Timer = 1, QueueProcess, PartProcess, FlushBuffer, SyncFile, FileLength,
    FreeSpace, ResizeFile, HashPart, HashRead, SaveMetadata, CommitMetadata,
    ReplaceMetadata, BackupMetadata, QueueLock, WriteSubmit, WriteComplete,
    BufferState, DrawItem, UpdateItem, QueueState, Shutdown, WriteQueueAge,
    DownloadRate, GlobalBufferBytes, WriteInFlight, MetadataStage, ExtentValidation,
    PreferencesStage, PreferencesIO, PreferencesSnapshot
};
struct Event {
    ULONGLONG sequence, qpc, span, kind, phase, thread, object, value, depth, duration;
};
struct Slot {
    volatile LONG busy;
    DWORD reserved;
    Event event;
};
const unsigned Capacity = 8192;
__declspec(selectany) Slot g_slots[Capacity] = {};
__declspec(selectany) __declspec(align(8)) volatile LONGLONG g_sequence = 0;
__declspec(selectany) __declspec(align(8)) volatile LONGLONG g_dropped = 0;
__declspec(selectany) __declspec(align(8)) volatile LONGLONG g_bufferBytes = 0;
__declspec(selectany) LARGE_INTEGER g_frequency = {};
__declspec(selectany) volatile LONG g_enabled = -1;

inline bool Enabled() noexcept
{
    const DWORD error = ::GetLastError();
    LONG state = ::InterlockedCompareExchange(&g_enabled, -2, -1);
    if (state == -1) {
        wchar_t value[2] = {};
        state = (::GetEnvironmentVariableW(L"EMULE_IO_DIAG", value, 2) == 1
            && value[0] == L'1' && ::QueryPerformanceFrequency(&g_frequency)) ? 1 : 0;
        ::InterlockedExchange(&g_enabled, state);
    }
    ::SetLastError(error);
    return state == 1; // concurrent initialization skips an event; never waits
}
inline ULONGLONG Now() noexcept
{
    if (!Enabled())
        return 0;
    const DWORD error = ::GetLastError();
    LARGE_INTEGER tick = {};
    ::QueryPerformanceCounter(&tick);
    ::SetLastError(error);
    return tick.QuadPart;
}
inline ULONGLONG Record(Kind kind, unsigned phase, const void* object = nullptr,
    ULONGLONG value = 0, ULONGLONG depth = 0, ULONGLONG span = 0,
    ULONGLONG duration = 0) noexcept
{
    if (!Enabled())
        return 0;
    const DWORD error = ::GetLastError();
    const ULONGLONG sequence = ::InterlockedIncrement64(&g_sequence);
    Slot& slot = g_slots[(sequence - 1) % Capacity];
    if (::InterlockedCompareExchange(&slot.busy, 1, 0) != 0) {
        ::InterlockedIncrement64(&g_dropped);
        ::SetLastError(error);
        return 0;
    }
    slot.event = Event{sequence, Now(), span, static_cast<ULONGLONG>(kind), phase, ::GetCurrentThreadId(),
        reinterpret_cast<ULONG_PTR>(object), value, depth, duration};
    ::InterlockedExchange(&slot.busy, 0);
    ::SetLastError(error);
    return sequence;
}
inline void TrackPayloadBytes(LONGLONG delta) noexcept
{
    // Flow control must remain correct even with the recorder disabled.
    DownloadWriteBudget::Track(delta);
    if (!Enabled())
        return;
    const DWORD error = ::GetLastError();
    const LONGLONG bytes = ::InterlockedExchangeAdd64(&g_bufferBytes, delta) + delta;
    Record(GlobalBufferBytes, 0, nullptr, static_cast<ULONGLONG>(bytes));
    ::SetLastError(error);
}
class Scope {
public:
    Scope(Kind kind, const void* object = nullptr, ULONGLONG value = 0,
        ULONGLONG depth = 0) noexcept
        : m_kind(kind), m_object(object), m_start(Now()), m_span(0)
    {
        if (m_start)
            m_span = Record(kind, 1, object, value, depth);
    }
    ~Scope() noexcept { Stop(); }
    void Stop() noexcept
    {
        if (m_start) {
            Record(m_kind, 2, m_object, 0, 0, m_span, Now() - m_start);
            m_start = 0;
        }
    }
private:
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    Kind m_kind;
    const void* m_object;
    ULONGLONG m_start, m_span;
};
} // namespace DownloadIoDiagnostics
