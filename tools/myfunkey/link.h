/* link.h - this FunKey's own code and the address of its own page. No internet needed:
 *   code   8 letters (40 bits), made once from the chip's number, /dev/urandom and the moment of a button
 *   key    PBKDF2-SHA256(code, "error.blue funkey", 50000), 32 bytes: only who typed the code has it
 *   id     the first 10 bytes of SHA-256(key), in 16 letters: this is what the QR shows
 * So the QR alone opens nothing: the page needs the code. public/my/index.html and src/fk.js do the same sums. */
#include <stdint.h>
#include <string.h>
static const char AL[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
#define ROUNDS 50000
typedef struct { uint32_t h[8]; uint64_t n; uint8_t b[64]; } sha_t;
#define RR(x, n) ((x) >> (n) | (x) << (32 - (n)))
static void sha_block(uint32_t *h, const uint8_t *p)
{
    static const uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t w[64], v[8]; int i;
    for (i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (; i < 64; i++) w[i] = w[i - 16] + (RR(w[i - 15], 7) ^ RR(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (RR(w[i - 2], 17) ^ RR(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(v, h, 32);
    for (i = 0; i < 64; i++) {
        uint32_t a = v[7] + (RR(v[4], 6) ^ RR(v[4], 11) ^ RR(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
        uint32_t b = (RR(v[0], 2) ^ RR(v[0], 13) ^ RR(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 28); v[4] += a; v[0] = a + b;
    }
    for (i = 0; i < 8; i++) h[i] += v[i];
}
static void sha_init(sha_t *s) { static const uint32_t I[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 }; memcpy(s->h, I, 32); s->n = 0; }
static void sha_add(sha_t *s, const void *d, size_t l) { const uint8_t *p = d; while (l--) { s->b[s->n++ & 63] = *p++; if (!(s->n & 63)) sha_block(s->h, s->b); } }
static void sha_end(sha_t *s, uint8_t o[32])
{
    uint64_t bits = s->n * 8; uint8_t x = 0x80; int i; sha_add(s, &x, 1); x = 0; while ((s->n & 63) != 56) sha_add(s, &x, 1);
    for (i = 7; i >= 0; i--) { x = (uint8_t)(bits >> (i * 8)); sha_add(s, &x, 1); }
    for (i = 0; i < 32; i++) o[i] = (uint8_t)(s->h[i / 4] >> (24 - i % 4 * 8));
}
/* text in letters of 5 bits */
static void b32(const uint8_t *d, int letters, char *o) { int i, k; for (i = 0; i < letters; i++) { int v = 0; for (k = 0; k < 5; k++) { int b = i * 5 + k; v = v << 1 | (d[b >> 3] >> (7 - (b & 7)) & 1); } o[i] = AL[v]; } o[letters] = 0; }
static void link_id(const char *code, char id[17])      /* code: 8 letters without the dash */
{
    static const char SALT[] = "error.blue funkey"; uint8_t k[64] = { 0 }, u[32], t[32], x[64]; sha_t in, out, s; int i, r;
    memcpy(k, code, 8);
    for (i = 0; i < 64; i++) x[i] = k[i] ^ 0x36;
    sha_init(&in); sha_add(&in, x, 64);
    for (i = 0; i < 64; i++) x[i] = k[i] ^ 0x5c;
    sha_init(&out); sha_add(&out, x, 64);
    s = in; sha_add(&s, SALT, sizeof SALT - 1); sha_add(&s, "\0\0\0\1", 4); sha_end(&s, u); s = out; sha_add(&s, u, 32); sha_end(&s, u); memcpy(t, u, 32);
    for (r = 1; r < ROUNDS; r++) { s = in; sha_add(&s, u, 32); sha_end(&s, u); s = out; sha_add(&s, u, 32); sha_end(&s, u); for (i = 0; i < 32; i++) t[i] ^= u[i]; }
    sha_init(&s); sha_add(&s, t, 32); sha_end(&s, u); b32(u, 16, id); for (i = 0; i < 16; i++) if (id[i] >= 'A') id[i] += 32;
}
