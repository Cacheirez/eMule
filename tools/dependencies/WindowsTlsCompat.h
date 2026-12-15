// SPDX-License-Identifier: GPL-2.0-or-later
// Build-time declarations for the Unicode file API expected by the intact tag.
// No Windows/MFC headers here: this header also precedes the app's PCH.
#pragma once
#ifdef __cplusplus
#include <stddef.h>
struct mbedtls_x509_crt;
struct mbedtls_pk_context;
int mbedtls_x509_crt_parse_file(mbedtls_x509_crt*, const wchar_t*);
int mbedtls_pk_parse_keyfile(mbedtls_pk_context*, const wchar_t*, const char*);
// Exact declaration of the existing implementation in pinned TF-PSA-Crypto.
extern "C" int mbedtls_sha1(const unsigned char*, size_t, unsigned char[20]);
#endif
