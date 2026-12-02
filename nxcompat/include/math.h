/* nxcompat math.h: NeXT math plus C99 classification macros and functions (musl libm). */
#ifndef NXCOMPAT_MATH_H
#define NXCOMPAT_MATH_H
#include_next <math.h>
#undef isnan
#undef isinf
#undef isfinite
#undef signbit
#undef HUGE_VAL
#define HUGE_VAL __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define isfinite(x) __builtin_isfinite(x)
#define isnormal(x) __builtin_isnormal(x)
#define signbit(x) __builtin_signbit(x)
#define fpclassify(x) __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x)
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#define M_PI 3.14159265358979323846
double trunc(double); float truncf(float); double round(double); float roundf(float);
long lround(double); long long llround(double); double rint(double); long lrint(double);
long long llrint(double); double nearbyint(double); double scalbn(double, int); float scalbnf(float, int);
double cbrt(double); double expm1(double); double log1p(double); double log2(double);
double exp2(double); double hypot(double, double); double fmin(double, double);
double fmax(double, double); double acosh(double); double asinh(double); double atanh(double);
double fma(double, double, double); double copysign(double, double); double nextafter(double, double);
double remainder(double, double); double logb(double); int ilogb(double); double tgamma(double);
double lgamma(double); double erf(double); double erfc(double); double fdim(double, double);
float fabsf(float); float sqrtf(float); float floorf(float); float ceilf(float);
#endif
