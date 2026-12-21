/* fkmath.h - safe replacements for maths functions that are broken in the
 * FunKey S C library (floor/ceil return their argument; sin/cos/tan wrong
 * beyond about +-7 rad). Include after <math.h> in every source file. */
#ifndef FKMATH_H
#define FKMATH_H
#include <math.h>
#include <stdint.h>
static inline double fk_floor(double x)
{
    double t;
    if (x > -2147483647.0 && x < 2147483647.0) t = (double)(int32_t)x;
    else if (x > -9.0e18 && x < 9.0e18) t = (double)(int64_t)x;
    else return x;
    return t > x ? t - 1.0 : t;
}
static inline double fk_ceil(double x)
{
    double t;
    if (x > -2147483647.0 && x < 2147483647.0) t = (double)(int32_t)x;
    else if (x > -9.0e18 && x < 9.0e18) t = (double)(int64_t)x;
    else return x;
    return t < x ? t + 1.0 : t;
}
static inline float fk_floorf(float x)
{
    float t;
    if (!(x > -2.0e9f && x < 2.0e9f)) return x;
    t = (float)(int32_t)x;
    return t > x ? t - 1.f : t;
}
static inline float fk_ceilf(float x)
{
    float t;
    if (!(x > -2.0e9f && x < 2.0e9f)) return x;
    t = (float)(int32_t)x;
    return t < x ? t + 1.f : t;
}
static inline float fk_wrapf(float a)
{
    if (a > 3.14159265f || a < -3.14159265f) a -= 6.28318531f * fk_floorf(a * 0.159154943f + 0.5f);
    return a;
}
static inline double fk_wrap(double a)
{
    if (a > 3.141592653589793 || a < -3.141592653589793) a -= 6.283185307179586 * fk_floor(a * 0.15915494309189535 + 0.5);
    return a;
}
static inline float  fk_sinf(float a)  { return (sinf)(fk_wrapf(a)); }
static inline float  fk_cosf(float a)  { return (cosf)(fk_wrapf(a)); }
static inline float  fk_tanf(float a)  { a = fk_wrapf(a); return (sinf)(a) / (cosf)(a); }
static inline double fk_sin(double a)  { return (sin)(fk_wrap(a)); }
static inline double fk_cos(double a)  { return (cos)(fk_wrap(a)); }
static inline double fk_tan(double a)  { a = fk_wrap(a); return (sin)(a) / (cos)(a); }
#define floor(x)  fk_floor(x)
#define ceil(x)   fk_ceil(x)
#define floorf(x) fk_floorf(x)
#define ceilf(x)  fk_ceilf(x)
#define sinf(x)   fk_sinf(x)
#define cosf(x)   fk_cosf(x)
#define tanf(x)   fk_tanf(x)
#define sin(x)    fk_sin(x)
#define cos(x)    fk_cos(x)
#define tan(x)    fk_tan(x)
#endif
