// SPDX-License-Identifier: GPL-2.0-or-later
#include "../dependencies/WindowsTlsCompat.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/pk.h"
#include "psa/crypto.h"
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

static int failures = 0;
static void check(bool result, const char* name) {
    printf("%s %s\n", result ? "PASS" : "FAIL", name);
    if (!result) ++failures;
}
int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 2;
    check(psa_crypto_init() == PSA_SUCCESS, "psa-init");
    const std::wstring root(argv[1]);
    const std::wstring unicode = root + L"/\u00e1\u6f22\u5b57/";
    // Both paths contain the same synthetic bytes. The narrow API is an oracle
    // for parse semantics, not for translating Unicode file names.
    for (const char* name : {"cert.pem", "cert.der", "invalid", "empty"}) {
        std::string ascii(root.begin(), root.end());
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
            std::string ascii(root.begin(), root.end());
            ascii += "/"; ascii += name;
            std::wstring wide = unicode + std::wstring(name, name + strlen(name));
            mbedtls_pk_context a, b;
            mbedtls_pk_init(&a); mbedtls_pk_init(&b);
            const int expected = mbedtls_pk_parse_keyfile(&a, ascii.c_str(), password);
            const int actual = mbedtls_pk_parse_keyfile(&b, wide.c_str(), password);
            const bool valid = std::string(name) == "key.pem" || std::string(name) == "key.der"
                || (std::string(name) == "encrypted.pem" && password && !strcmp(password, "lab-only"));
            check(expected == actual && (valid ? actual == 0 : actual != 0), name);
            if (actual == 0)
                check(mbedtls_pk_get_type(&a) == mbedtls_pk_get_type(&b)
                    && mbedtls_pk_get_bitlen(&a) == 2048 && mbedtls_pk_check_pair(&a, &b) == 0, "key-content");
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
