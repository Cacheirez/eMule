// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <windows.h>
namespace PortableTestMode {
inline bool Enabled() noexcept {
#ifdef EMULE_PORTABLE_TEST_BUILD
    return true; // this executable always keeps configuration beside itself
#else
    // Explicit normal portable profile, independent of the test-build hooks.
    // Checked once at startup, never on a tooltip/timer path.
    static const bool local=[]() noexcept {
        wchar_t path[MAX_PATH]={};const DWORD length=::GetModuleFileNameW(nullptr,path,MAX_PATH);
        if(!length||length>=MAX_PATH)return false;
        DWORD base=length;while(base&&path[base-1]!=L'\\'&&path[base-1]!=L'/')--base;
        const wchar_t marker[]=L"emule.portable";
        if(!base||base+sizeof(marker)/sizeof(marker[0])>MAX_PATH)return false;
        ::CopyMemory(path+base,marker,sizeof(marker));
        const DWORD attributes=::GetFileAttributesW(path);
        return attributes!=INVALID_FILE_ATTRIBUTES&&(attributes&FILE_ATTRIBUTE_DIRECTORY)==0;
    }();
    return local;
#endif
}
}
