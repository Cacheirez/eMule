// SPDX-License-Identifier: GPL-2.0-or-later
// Worker-thread IOCP scheduling, shared by the application and native fixture.
#pragma once
#include <windows.h>

namespace BoundedWritePump {
const unsigned Capacity = 32;
const DWORD PollMilliseconds = 1000; // also recover progress if posting a wake fails
const ULONG_PTR WakeKey = ~static_cast<ULONG_PTR>(0);

struct Packet {
    DWORD bytes, error;
    ULONG_PTR key;
    OVERLAPPED* overlapped;
};
inline DWORD CompletionError(DWORD bytes, DWORD expected, DWORD error) {
    return error ? error : bytes == expected ? 0 : ERROR_WRITE_FAULT;
}
inline Packet Receive(HANDLE port, DWORD timeout) {
    Packet p = {};
    if (!::GetQueuedCompletionStatus(port, &p.bytes, &p.key, &p.overlapped, timeout))
        p.error = ::GetLastError(); // preserve failed completions with non-null OVERLAPPED
    return p;
}
template<class Backend>
DWORD Deliver(Backend& backend, const Packet& p) {
    if (p.overlapped) backend.Complete(p.bytes, p.key, p.overlapped, p.error);
    else if (p.error) return p.error;
    else if (p.key == WakeKey) backend.WakeConsumed();
    else return ERROR_INVALID_DATA;
    return 0;
}
// Backend owns all request memory until Complete. SubmitOne consumes one queued
// job even on immediate failure; failed submissions never acquire a kernel slot.
template<class Backend>
DWORD Run(HANDLE port, Backend& backend) {
    for (;;) {
        backend.Collect();
        unsigned attempts = 0;
        while (backend.Queued() && backend.Pending() < Capacity && attempts < Capacity) {
            backend.SubmitOne();
            ++attempts;
        }
        backend.Collect(); // a bounded local staging list may have more incoming work
        if (backend.StopRequested() && !backend.Queued() && !backend.Pending()) return 0;
        // A batch of immediate failures or partial retirement needs no new packet
        // to make progress. In particular, never sleep with queued work and room.
        if (backend.Queued() && backend.Pending() < Capacity) continue;
        Packet p = Receive(port, PollMilliseconds);
        if (!p.overlapped && p.error == WAIT_TIMEOUT) continue;
        DWORD error = Deliver(backend, p);
        if (error) return error;
        // Retire everything currently available before admitting another batch.
        for (;;) {
            p = Receive(port, 0);
            if (!p.overlapped && p.error == WAIT_TIMEOUT) break;
            error = Deliver(backend, p);
            if (error) return error;
        }
    }
}
}
