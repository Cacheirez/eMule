// SPDX-License-Identifier: GPL-2.0-or-later
// Unicode adaptation of Mbed TLS 4.2.0 pkparse.c / x509_crt.c file helpers.
// Original helpers: Copyright The Mbed TLS Contributors, dual Apache-2.0 OR
// GPL-2.0-or-later; this adaptation uses the GPL-2.0-or-later option.
#include "WindowsTlsCompat.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/pk.h"
#include "mbedtls/platform.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/private/sha1.h" // compiler verifies the pinned SHA-1 declaration
#include <stdio.h>
#include <string.h>

namespace {
struct FileBuffer {
    unsigned char* data = nullptr;
    size_t length = 0;
    size_t allocated = 0;
    ~FileBuffer() {
        if (data) {
            mbedtls_platform_zeroize(data, allocated);
            mbedtls_free(data);
        }
    }
    FileBuffer() = default;
    FileBuffer(const FileBuffer&) = delete;
    FileBuffer& operator=(const FileBuffer&) = delete;
};

int LoadUnicodeFile(const wchar_t* path, FileBuffer& buffer)
{
    FILE* file = path ? _wfopen(path, L"rb") : nullptr;
    if (!file)
        return MBEDTLS_ERR_PK_FILE_IO_ERROR;
    // Same secret-buffering policy as the upstream narrow-path helper.
    mbedtls_setbuf(file, nullptr);
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return MBEDTLS_ERR_PK_FILE_IO_ERROR;
    }
    const long size = ftell(file);
    if (size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return MBEDTLS_ERR_PK_FILE_IO_ERROR;
    }
    buffer.length = static_cast<size_t>(size);
    buffer.allocated = buffer.length + 1;
    if (!buffer.allocated || !(buffer.data = static_cast<unsigned char*>(
            mbedtls_calloc(1, buffer.allocated)))) {
        fclose(file);
        return MBEDTLS_ERR_PK_ALLOC_FAILED;
    }
    const size_t read = fread(buffer.data, 1, buffer.length, file);
    fclose(file);
    if (read != buffer.length)
        return MBEDTLS_ERR_PK_FILE_IO_ERROR;
    // Upstream passes a terminator to PEM parsers, but not to DER parsers.
    if (strstr(reinterpret_cast<const char*>(buffer.data), "-----BEGIN "))
        ++buffer.length;
    return 0;
}
}

int mbedtls_x509_crt_parse_file(mbedtls_x509_crt* chain, const wchar_t* path)
{
    FileBuffer buffer;
    const int result = LoadUnicodeFile(path, buffer);
    return result ? result : mbedtls_x509_crt_parse(chain, buffer.data, buffer.length);
}

int mbedtls_pk_parse_keyfile(mbedtls_pk_context* context, const wchar_t* path,
                            const char* password)
{
    FileBuffer buffer;
    const int result = LoadUnicodeFile(path, buffer);
    if (result)
        return result;
    return mbedtls_pk_parse_key(context, buffer.data, buffer.length,
        reinterpret_cast<const unsigned char*>(password), password ? strlen(password) : 0);
}
