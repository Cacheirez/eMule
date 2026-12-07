// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../srchybrid/DownloadIoDiagnostics.h"
#include <cassert>
#include <cstdio>
#include <thread>
#include <vector>
#include <stdexcept>
namespace D = DownloadIoDiagnostics;
extern const void* RecorderAddressFromPeer();
int main(int argc, char** argv)
{
    static_assert(sizeof(D::Event) == 80, "decoder layout");
    static_assert(sizeof(D::Slot) == 88, "decoder layout");
    const bool enabled = argc > 1 && argv[1][0] == '1';
    SetEnvironmentVariableW(L"EMULE_IO_DIAG", enabled ? L"1" : L"0");
    SetLastError(12345);
    assert(D::Enabled() == enabled);
    { D::Scope scope(D::SyncFile); }
    assert(GetLastError() == 12345);
    assert(RecorderAddressFromPeer() == D::g_slots);
    if (!enabled) {
        assert(D::g_sequence == 0);
        puts("PASS disabled: no events; shared state; LastError preserved");
        return 0;
    }
    const auto previous = D::g_sequence;
    try { D::Scope scope(D::HashPart); throw std::runtime_error("test"); }
    catch (const std::runtime_error&) {}
    assert(D::g_sequence == previous + 2);
    D::TrackPayloadBytes(4096);
    assert(D::g_bufferBytes == 4096);
    D::TrackPayloadBytes(-4096);
    assert(D::g_bufferBytes == 0);
    // Force a busy target: the producer must drop instead of waiting.
    D::Slot& busy = D::g_slots[D::g_sequence % D::Capacity];
    busy.busy = 1;
    const auto dropped = D::g_dropped;
    assert(D::Record(D::BufferState, 0) == 0);
    assert(D::g_dropped == dropped + 1);
    busy.busy = 0;
    std::vector<std::thread> threads;
    for (unsigned t = 0; t < 4; ++t)
        threads.emplace_back([t] {
            for (unsigned i = 0; i < 20000; ++i) {
                SetLastError(42);
                D::Record(D::BufferState, 0, nullptr, t, i);
                assert(GetLastError() == 42);
            }
        });
    for (auto& thread : threads) thread.join();
    unsigned valid = 0;
    for (const auto& slot : D::g_slots) {
        assert(!slot.busy);
        if (slot.event.sequence) {
            assert(slot.event.kind <= D::GlobalBufferBytes);
            ++valid;
        }
    }
    assert(valid == D::Capacity);
    // Same binary layout as WinDbg .writemem on the stopped ring.
    FILE* file = nullptr;
    assert(fopen_s(&file, "evidence/recorder-test.bin", "wb") == 0);
    assert(fwrite(D::g_slots, sizeof(D::g_slots), 1, file) == 1);
    assert(fclose(file) == 0);
    printf("PASS enabled: 4 producers, wrap, busy drop, unwind, shared state; slots=%u bytes=%zu qpc=%lld dropped=%lld\n",
        valid, sizeof(D::g_slots), D::g_frequency.QuadPart, D::g_dropped);
}
