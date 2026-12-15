// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
namespace PortableTestMode {
inline bool Enabled() noexcept {
#ifdef EMULE_PORTABLE_TEST_BUILD
    return true; // this executable always keeps configuration beside itself
#else
    return false;
#endif
}
}
