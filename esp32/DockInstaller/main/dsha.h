/* dsha.h - SHA-256 for the dock: the ESP32-S3's hardware one through mbedTLS, or OpenSSL in the PC test build. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef ESP_PLATFORM
#include "mbedtls/sha256.h"
typedef mbedtls_sha256_context dsha_t;
static inline void dsha_init(dsha_t *c) { mbedtls_sha256_init(c); mbedtls_sha256_starts(c, 0); }
static inline void dsha_update(dsha_t *c, const void *d, size_t n) { mbedtls_sha256_update(c, (const unsigned char *)d, n); }
static inline void dsha_final(dsha_t *c, uint8_t out[32]) { mbedtls_sha256_finish(c, out); mbedtls_sha256_free(c); }
static inline void dsha_clone(dsha_t *dst, const dsha_t *src) { mbedtls_sha256_init(dst); mbedtls_sha256_clone(dst, src); }
static inline void dsha_free(dsha_t *c) { mbedtls_sha256_free(c); }
#else
#include <openssl/sha.h>
typedef SHA256_CTX dsha_t;
static inline void dsha_init(dsha_t *c) { SHA256_Init(c); }
static inline void dsha_update(dsha_t *c, const void *d, size_t n) { SHA256_Update(c, d, n); }
static inline void dsha_final(dsha_t *c, uint8_t out[32]) { SHA256_Final(out, c); }
static inline void dsha_clone(dsha_t *dst, const dsha_t *src) { *dst = *src; }
static inline void dsha_free(dsha_t *c) { (void)c; }
#endif

/* 32 bytes -> 64 lower-case hex digits + NUL */
static inline void dsha_hex(const uint8_t d[32], char out[65])
{
    static const char hx[] = "0123456789abcdef";
    for (int i = 0; i < 32; i++) { out[2 * i] = hx[d[i] >> 4]; out[2 * i + 1] = hx[d[i] & 15]; }
    out[64] = 0;
}
