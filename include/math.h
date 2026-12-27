#ifndef MATH_H
#define MATH_H
#include "libc.h"
typedef float float_t;
typedef double double_t;
#define HUGE_VAL  __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define HUGE_VALL __builtin_huge_vall()
#define INFINITY  __builtin_inff()
#define NAN       __builtin_nanf("")
enum { FP_NAN, FP_INFINITE, FP_ZERO, FP_SUBNORMAL, FP_NORMAL };
#define FP_ILOGB0 (-__INT_MAX__ - 1)
#define FP_ILOGBNAN (-__INT_MAX__ - 1)
#define MATH_ERRNO 1
#define MATH_ERREXCEPT 2
#define math_errhandling (MATH_ERRNO | MATH_ERREXCEPT)
#define fpclassify(x) __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x)
#define isfinite(x) __builtin_isfinite(x)
#define isinf(x) __builtin_isinf(x)
#define isnan(x) __builtin_isnan(x)
#define isnormal(x) __builtin_isnormal(x)
#define signbit(x) __builtin_signbit(x)
#define isgreater(x, y) __builtin_isgreater(x, y)
#define isgreaterequal(x, y) __builtin_isgreaterequal(x, y)
#define isless(x, y) __builtin_isless(x, y)
#define islessequal(x, y) __builtin_islessequal(x, y)
#define islessgreater(x, y) __builtin_islessgreater(x, y)
#define isunordered(x, y) __builtin_isunordered(x, y)
#define M_E        2.7182818284590452354
#define M_LOG2E    1.4426950408889634074
#define M_LOG10E   0.43429448190325182765
#define M_LN2      0.69314718055994530942
#define M_LN10     2.30258509299404568402
#define M_PI       3.14159265358979323846
#define M_PI_2     1.57079632679489661923
#define M_PI_4     0.78539816339744830962
#define M_1_PI     0.31830988618379067154
#define M_2_PI     0.63661977236758134308
#define M_2_SQRTPI 1.12837916709551257390
#define M_SQRT2    1.41421356237309504880
#define M_SQRT1_2  0.70710678118654752440
#define MAXFLOAT __FLT_MAX__
extern int signgam;

#define __U(n) float n##f(float); double n(double); long double n##l(long double);
#define __B(n) float n##f(float, float); double n(double, double); long double n##l(long double, long double);
#define __E(t, n) t n##f(float); t n(double); t n##l(long double);
__U(acos) __U(acosh) __U(asin) __U(asinh) __U(atan) __U(atanh) __U(cbrt) __U(ceil) __U(cos) __U(cosh) __U(erf) __U(erfc)
__U(exp) __U(exp2) __U(expm1) __U(fabs) __U(floor) __U(lgamma) __U(log) __U(log10) __U(log1p) __U(log2) __U(logb)
__U(nearbyint) __U(rint) __U(round) __U(sin) __U(sinh) __U(sqrt) __U(tan) __U(tanh) __U(tgamma) __U(trunc)
__B(atan2) __B(copysign) __B(fdim) __B(fmax) __B(fmin) __B(fmod) __B(hypot) __B(nextafter) __B(pow) __B(remainder)
__E(int, ilogb) __E(long, lrint) __E(long, lround) __E(long long, llrint) __E(long long, llround)
#undef __U
#undef __B
#undef __E
float fmaf(float, float, float); double fma(double, double, double); long double fmal(long double, long double, long double);
float frexpf(float, int *); double frexp(double, int *); long double frexpl(long double, int *);
float ldexpf(float, int); double ldexp(double, int); long double ldexpl(long double, int);
float scalbnf(float, int); double scalbn(double, int); long double scalbnl(long double, int);
float scalblnf(float, long); double scalbln(double, long); long double scalblnl(long double, long);
float modff(float, float *); double modf(double, double *); long double modfl(long double, long double *);
float remquof(float, float, int *); double remquo(double, double, int *); long double remquol(long double, long double, int *);
float nanf(const char *); double nan(const char *); long double nanl(const char *);
float nexttowardf(float, long double); double nexttoward(double, long double); long double nexttowardl(long double, long double);
double j0(double), j1(double), jn(int, double), y0(double), y1(double), yn(int, double);
#endif
