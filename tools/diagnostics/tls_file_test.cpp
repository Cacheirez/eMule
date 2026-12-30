// SPDX-License-Identifier: GPL-2.0-or-later
#include "../dependencies/WindowsTlsCompat.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/pk.h"
#include "psa/crypto.h"
#include "mbedtls/threading.h"
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

static int failures = 0;
// Match the application's TLS initialisation. This fixture is single-threaded;
// it checks file parsing, not the application's condition-variable contract.
static int mutexInit(mbedtls_platform_mutex_t* m) {
    InitializeCriticalSection(&m->cs); m->is_valid = 1; return 0;
}
static void mutexFree(mbedtls_platform_mutex_t* m) {
    if (m->is_valid) { DeleteCriticalSection(&m->cs); m->is_valid = 0; }
}
static int mutexLock(mbedtls_platform_mutex_t* m) { EnterCriticalSection(&m->cs); return 0; }
static int mutexUnlock(mbedtls_platform_mutex_t* m) { LeaveCriticalSection(&m->cs); return 0; }
static int condInit(mbedtls_platform_condition_variable_t*) { return 0; }
static void condFree(mbedtls_platform_condition_variable_t*) {}
static int condSignal(mbedtls_platform_condition_variable_t*) { return 0; }
static int condWait(mbedtls_platform_condition_variable_t*, mbedtls_platform_mutex_t*) { return 0; }
static void check(bool result, const char* name) {
    printf("%s %s\n", result ? "PASS" : "FAIL", name);
    if (!result) ++failures;
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 2;
    mbedtls_threading_set_alt(mutexInit, mutexFree, mutexLock, mutexUnlock,
        condInit, condFree, condSignal, condSignal, condWait);
    check(psa_crypto_init() == PSA_SUCCESS, "psa-init");
    const std::wstring root(argv[1]);
    std::string asciiRoot;
    for (wchar_t c : root) {
        if (c > 127) return 2; // The narrow-path oracle must use an ASCII root.
        asciiRoot.push_back(static_cast<char>(c));
    }
    const std::wstring unicode = root + L"/\u00e1\u6f22\u5b57/";
    // Both paths contain the same synthetic bytes. The narrow API is an oracle
    // for parse semantics, not for translating Unicode file names.
    for (const char* name : {"cert.pem", "cert.der", "invalid", "empty"}) {
        std::string ascii(asciiRoot);
        ascii += "/"; ascii += name;
        std::wstring wide = unicode + std::wstring(name, name + strlen(name));
        mbedtls_x509_crt a, b;
        mbedtls_x509_crt_init(&a); mbedtls_x509_crt_init(&b);
        const int expected = mbedtls_x509_crt_parse_file(&a, ascii.c_str());
        const int actual = mbedtls_x509_crt_parse_file(&b, wide.c_str());
        const bool valid = std::string(name).find("cert.") == 0;
        check(expected == actual && (valid ? actual == 0 : actual != 0), name);
        if (valid && actual == 0)
            check(a.raw.len == b.raw.len && !memcmp(a.raw.p, b.raw.p, a.raw.len), "certificate-content");
        mbedtls_x509_crt_free(&a); mbedtls_x509_crt_free(&b);
    }
    for (const char* name : {"key.pem", "key.der", "encrypted.pem", "invalid", "empty"}) {
        for (const char* password : {static_cast<const char*>(nullptr), "lab-only", "wrong"}) {
            std::string ascii(asciiRoot);
            ascii += "/"; ascii += name;
            std::wstring wide = unicode + std::wstring(name, name + strlen(name));
            mbedtls_pk_context a, b;
            mbedtls_pk_init(&a); mbedtls_pk_init(&b);
            const int expected = mbedtls_pk_parse_keyfile(&a, ascii.c_str(), password);
            const int actual = mbedtls_pk_parse_keyfile(&b, wide.c_str(), password);
            const bool valid = std::string(name) == "key.pem" || std::string(name) == "key.der"
                || (std::string(name) == "encrypted.pem" && password && !strcmp(password, "lab-only"));
            check(expected == actual && (valid ? actual == 0 : actual != 0), name);
            if (actual == 0 && expected == 0) {
                unsigned char publicA[512] = {}, publicB[512] = {};
                const int sizeA = mbedtls_pk_write_pubkey_der(&a, publicA, sizeof(publicA));
                const int sizeB = mbedtls_pk_write_pubkey_der(&b, publicB, sizeof(publicB));
                check(mbedtls_pk_get_bitlen(&a) == 2048 && mbedtls_pk_get_bitlen(&b) == 2048
                    && sizeA > 0 && sizeA == sizeB
                    && !memcmp(publicA + sizeof(publicA) - sizeA, publicB + sizeof(publicB) - sizeB, sizeA), "key-content");
            }
            mbedtls_pk_free(&a); mbedtls_pk_free(&b);
        }
    }
    mbedtls_x509_crt cert; mbedtls_x509_crt_init(&cert);
    mbedtls_pk_context key; mbedtls_pk_init(&key);
    check(mbedtls_x509_crt_parse_file(&cert, (unicode + L"missing").c_str()) != 0, "missing-cert");
    check(mbedtls_pk_parse_keyfile(&key, (unicode + L"missing").c_str(), nullptr) != 0, "missing-key");
    check(mbedtls_x509_crt_parse_file(&cert, static_cast<const wchar_t*>(nullptr)) != 0, "null-cert-path");
    check(mbedtls_pk_parse_keyfile(&key, static_cast<const wchar_t*>(nullptr), nullptr) != 0, "null-key-path");
    mbedtls_pk_free(&key); mbedtls_x509_crt_free(&cert);
    printf("failures=%d\n", failures);
    return failures ? 1 : 0;
}
