/* fkmathwrap.c - the FunKey S libm (musl built with aggressive float optimisation) returns
 * floor()/ceil() unchanged, wrong sin/cos/tan beyond about +-7 rad, and exp/exp2/pow/log off by
 * up to 1 %. fake-08's sound code uses floor, exp2, pow, sin and cos, so the FunKey build links
 * with -Wl,--wrap=<name> and every call lands here. Only bit tricks and + - * / are used, and the
 * results match the PC's libm to about 1e-14 (double) or 1 ulp-ish (float).
 */
#include <stdint.h>
#include <string.h>

double __real_sin(double); double __real_cos(double);
float __real_sinf(float); float __real_cosf(float);

static inline uint64_t dbits(double x) { uint64_t u; memcpy(&u, &x, 8); return u; }
static inline double bitsd(uint64_t u) { double x; memcpy(&x, &u, 8); return x; }

double __wrap_floor(double x)
{
    uint64_t u = dbits(x);
    int e = (int)((u >> 52) & 0x7ff) - 1023;
    if (e >= 52) return x;                       /* already whole (or inf/nan) */
    if (e < 0) return (u >> 63) ? (x == 0.0 ? x : -1.0) : 0.0 * x;
    uint64_t m = 0x000fffffffffffffULL >> e;
    if ((u & m) == 0) return x;
    if (u >> 63) u += m;                         /* negative: round away from zero */
    u &= ~m;
    return bitsd(u);
}

double __wrap_ceil(double x) { return -__wrap_floor(-x); }

static double reduce(double a)                   /* to -pi..pi */
{
    if (a > 3.141592653589793 || a < -3.141592653589793)
        a -= 6.283185307179586 * __wrap_floor(a * 0.15915494309189535 + 0.5);
    return a;
}
double __wrap_sin(double a) { return __real_sin(reduce(a)); }
double __wrap_cos(double a) { return __real_cos(reduce(a)); }
double __wrap_tan(double a) { a = reduce(a); return __real_sin(a) / __real_cos(a); }
float __wrap_sinf(float a) { return __real_sinf((float)reduce(a)); }
float __wrap_cosf(float a) { return __real_cosf((float)reduce(a)); }
float __wrap_tanf(float a) { double r = reduce(a); return (float)(__real_sin(r) / __real_cos(r)); }

/* 2^x: whole part into the exponent, 2^f for f in [-0.5, 0.5] by its Taylor series */
double __wrap_exp2(double x)
{
    if (x != x) return x;
    if (x > 1024.0) return bitsd(0x7ff0000000000000ULL);
    if (x < -1075.0) return 0.0;
    double n = __wrap_floor(x + 0.5), f = (x - n) * 0.6931471805599453;
    double term = 1.0, sum = 1.0;
    for (int k = 1; k < 18; k++) { term *= f / k; sum += term; }
    int e = (int)n;
    /* scale by 2^e in two steps so subnormals and 2^1024 edge cases stay right */
    int e1 = e / 2, e2 = e - e1;
    return sum * bitsd((uint64_t)(e1 + 1023) << 52) * bitsd((uint64_t)(e2 + 1023) << 52);
}

/* log2(x) for x > 0: exponent + 2*atanh(z)/ln2 with the mantissa in [sqrt(.5), sqrt(2)) */
double __wrap_log2(double x)
{
    if (!(x > 0.0)) return x == 0.0 ? -bitsd(0x7ff0000000000000ULL) : bitsd(0x7ff8000000000000ULL);
    uint64_t u = dbits(x);
    int e = (int)((u >> 52) & 0x7ff);
    if (e == 0x7ff) return x;
    if (e == 0) { x *= 4503599627370496.0; u = dbits(x); e = (int)((u >> 52) & 0x7ff) - 52; }
    e -= 1023;
    double m = bitsd((u & 0x000fffffffffffffULL) | 0x3ff0000000000000ULL);   /* [1, 2) */
    if (m > 1.4142135623730951) { m *= 0.5; e++; }
    double z = (m - 1.0) / (m + 1.0), z2 = z * z, t = z, s = 0.0;
    for (int k = 1; k < 40; k += 2) { s += t / k; t *= z2; }
    return e + 2.0 * s * 1.4426950408889634;
}

double __wrap_exp(double x) { return __wrap_exp2(x * 1.4426950408889634); }
double __wrap_log(double x) { return __wrap_log2(x) * 0.6931471805599453; }

double __wrap_pow(double x, double y)
{
    if (y == 0.0) return 1.0;
    if (x == 1.0) return 1.0;
    if (x > 0.0) return __wrap_exp2(y * __wrap_log2(x));
    if (x == 0.0) return y > 0.0 ? 0.0 : bitsd(0x7ff0000000000000ULL);
    /* negative base: only whole powers are real */
    if (__wrap_floor(y) != y) return bitsd(0x7ff8000000000000ULL);
    double r = __wrap_exp2(y * __wrap_log2(-x));
    double half = y * 0.5;
    return __wrap_floor(half) == half ? r : -r;
}

float __wrap_expf(float x) { return (float)__wrap_exp(x); }
float __wrap_exp2f(float x) { return (float)__wrap_exp2(x); }
float __wrap_logf(float x) { return (float)__wrap_log(x); }
float __wrap_log2f(float x) { return (float)__wrap_log2(x); }
float __wrap_powf(float x, float y) { return (float)__wrap_pow(x, y); }

void __real_sincosf(float, float *, float *);
void __wrap_sincosf(float a, float *s, float *c) { __real_sincosf((float)reduce(a), s, c); }
