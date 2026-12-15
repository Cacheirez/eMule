// SPDX-License-Identifier: GPL-2.0-or-later
// Admission high/low water marks for payload awaiting disk completion. Socket
// framing/decompression buffers and a receive already in progress are separate.
#pragma once
#include <windows.h>
namespace DownloadWriteBudget {
const LONGLONG HighWater = 128LL * 1024 * 1024;
const LONGLONG LowWater = 64LL * 1024 * 1024;
__declspec(selectany) __declspec(align(8)) volatile LONGLONG g_bytes = 0;
__declspec(selectany) volatile LONG g_paused = 0;
inline void Track(LONGLONG delta) noexcept { ::InterlockedExchangeAdd64(&g_bytes, delta); }
inline LONGLONG Bytes() noexcept { return ::InterlockedCompareExchange64(&g_bytes, 0, 0); }
inline bool Paused() noexcept {
    const LONGLONG bytes = Bytes();
    if (bytes >= HighWater) ::InterlockedExchange(&g_paused, 1);
    else if (bytes <= LowWater) ::InterlockedExchange(&g_paused, 0);
    return ::InterlockedCompareExchange(&g_paused, 0, 0) != 0;
}
}
