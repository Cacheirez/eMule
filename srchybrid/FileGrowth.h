// SPDX-License-Identifier: GPL-2.0-or-later
// Worker-only, grow-only operation. No shared file-position changes, no IOCP
// association, and no new OS API dependency beyond the existing XP target.
#pragma once
#include <windows.h>

namespace FileGrowth {
inline BOOL WINAPI GrowOnly(HANDLE pinned, LPCWSTR path, ULONGLONG minimum) {
    if (!minimum || minimum > 0x7fffffffffffffffULL) {
        ::SetLastError(ERROR_INVALID_PARAMETER); return FALSE;
    }
    BY_HANDLE_FILE_INFORMATION original = {};
    if (!::GetFileInformationByHandle(pinned, &original)) return FALSE;
    // The pinned ordinary handle denies deletion while this name is reopened.
    // Verify identity as well, including against a renamed parent directory.
    HANDLE file = ::CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    DWORD error = 0;
    BY_HANDLE_FILE_INFORMATION reopened = {};
    LARGE_INTEGER size = {};
    if (!::GetFileInformationByHandle(file, &reopened)) error = ::GetLastError();
    else if ((!original.nFileIndexHigh && !original.nFileIndexLow)
        || original.dwVolumeSerialNumber != reopened.dwVolumeSerialNumber
        || original.nFileIndexHigh != reopened.nFileIndexHigh
        || original.nFileIndexLow != reopened.nFileIndexLow)
        error = ERROR_FILE_INVALID;
    else if (!::GetFileSizeEx(file, &size)) error = ::GetLastError();
    else if (static_cast<ULONGLONG>(size.QuadPart) < minimum) {
        LARGE_INTEGER target; target.QuadPart = static_cast<LONGLONG>(minimum);
        if (!::SetFilePointerEx(file, target, nullptr, FILE_BEGIN) || !::SetEndOfFile(file))
            error = ::GetLastError();
    }
    ::CloseHandle(file);
    if (error) ::SetLastError(error);
    return error == 0;
}
}
