/* nombres complexes : calcules en long double. Les cas particuliers (infinis, NaN, zeros signes)
   ne sont pas tous traites. */
#include <libc.h>
#include <math.h>
#include <complex.h>

typedef long double R;
typedef long double _Complex Z;
#define C(a, b) __builtin_complex((R)(a), (R)(b))
#define X __real__ z
#define Y __imag__ z
static R e_cabs(Z z) { return hypotl(X, Y); }
static R e_carg(Z z) { return atan2l(Y, X); }
static R e_creal(Z z) { return X; }
static R e_cimag(Z z) { return Y; }
static Z e_conj(Z z) { return C(X, -Y); }
static Z e_cproj(Z z) { return isinf(X) || isinf(Y) ? C(INFINITY, copysignl(0, Y)) : z; }
static Z e_cexp(Z z)
{
    R m = expl(X);
    return Y == 0 ? C(m, Y) : C(m * cosl(Y), m * sinl(Y));
}
static Z e_clog(Z z) { return C(logl(e_cabs(z)), e_carg(z)); }
static Z e_csqrt(Z z)
{
    if (X == 0 && Y == 0) return C(0, Y);
    if (isinf(Y)) return C(INFINITY, Y);
    R t = sqrtl((fabsl(X) + e_cabs(z)) / 2);
    return X >= 0 ? C(t, Y / (2 * t)) : C(fabsl(Y) / (2 * t), copysignl(t, Y));
}
static Z e_csinh(Z z) { return Y == 0 ? C(sinhl(X), Y) : C(sinhl(X) * cosl(Y), coshl(X) * sinl(Y)); }
static Z e_ccosh(Z z) { return Y == 0 ? C(coshl(X), X * Y) : C(coshl(X) * cosl(Y), sinhl(X) * sinl(Y)); }
static Z e_ctanh(Z z)
{
    if (fabsl(X) > 40) return C(copysignl(1, X), copysignl(0, sinl(2 * Y)));
    R t = tanl(Y), s = sinhl(X), b = 1 + t * t, r = sqrtl(1 + s * s), d = 1 + b * s * s;
    return C(b * r * s / d, t / d);
}
/* les fonctions circulaires : f(z) = -i fh(i z) */
static Z fois_i(Z z) { return C(-Y, X); }
static Z fois_moins_i(Z z) { return C(Y, -X); }
static Z e_csin(Z z) { return fois_moins_i(e_csinh(fois_i(z))); }
static Z e_ccos(Z z) { return e_ccosh(fois_i(z)); }
static Z e_ctan(Z z) { return fois_moins_i(e_ctanh(fois_i(z))); }
/* arcs : formules de Kahan, qui respectent les coupures */
static Z e_cacos(Z z)
{
    Z a = e_csqrt(C(1 - X, -Y)), b = e_csqrt(C(1 + X, Y));
    return C(2 * atan2l(__real__ a, __real__ b), asinhl(__real__ b * __imag__ a - __imag__ b * __real__ a));
}
static Z e_cacosh(Z z)
{
    Z a = e_csqrt(C(X - 1, Y)), b = e_csqrt(C(X + 1, Y));
    return C(asinhl(__real__ a * __real__ b + __imag__ a * __imag__ b), 2 * atan2l(__imag__ a, __real__ b));
}
static Z e_casinh(Z z);
static Z e_casin(Z z)
{
    Z a = e_csqrt(C(1 - X, -Y)), b = e_csqrt(C(1 + X, Y));
    return C(atan2l(X, __real__ a * __real__ b - __imag__ a * __imag__ b), asinhl(__real__ a * __imag__ b - __imag__ a * __real__ b));
}
static Z e_casinh(Z z) { return fois_moins_i(e_casin(fois_i(z))); }
static Z e_catanh(Z z)
{
    R d = (1 - X) * (1 - X) + Y * Y;
    return C(log1pl(4 * X / d) / 4, atan2l(2 * Y, (1 - X) * (1 + X) - Y * Y) / 2);
}
static Z e_catan(Z z) { return fois_moins_i(e_catanh(fois_i(z))); }
static Z e_cpow(Z a, Z b)
{
    if (a == 0) return __real__ b > 0 ? C(0, 0) : C(NAN, NAN);
    Z l = e_clog(a);
    return e_cexp(C(__real__ b * __real__ l - __imag__ b * __imag__ l, __real__ b * __imag__ l + __imag__ b * __real__ l));
}

/* produit et quotient complexes, que le compilateur appelle */
#define OPERATIONS(T, s) \
    T _Complex __mul##s##c3(T a, T b, T c, T d) { return __builtin_complex((T)((R)a * c - (R)b * d), (T)((R)a * d + (R)b * c)); } \
    T _Complex __div##s##c3(T a, T b, T c, T d) { \
        if (c == 0 && d == 0) return __builtin_complex((T)(a / c), (T)(b / c)); \
        R r, n; \
        if (fabsl(c) >= fabsl(d)) { r = (R)d / c; n = c + d * r; return __builtin_complex((T)((a + b * r) / n), (T)((b - a * r) / n)); } \
        r = (R)c / d; n = c * r + d; return __builtin_complex((T)((a * r + b) / n), (T)((b * r - a) / n)); }
OPERATIONS(float, s)
OPERATIONS(double, d)
OPERATIONS(long double, x)

float cabsf(float _Complex z) { return (float)e_cabs((Z)z); }
double cabs(double _Complex z) { return (double)e_cabs((Z)z); }
long double cabsl(long double _Complex z) { return (long double)e_cabs((Z)z); }
float cargf(float _Complex z) { return (float)e_carg((Z)z); }
double carg(double _Complex z) { return (double)e_carg((Z)z); }
long double cargl(long double _Complex z) { return (long double)e_carg((Z)z); }
float crealf(float _Complex z) { return (float)e_creal((Z)z); }
double creal(double _Complex z) { return (double)e_creal((Z)z); }
long double creall(long double _Complex z) { return (long double)e_creal((Z)z); }
float cimagf(float _Complex z) { return (float)e_cimag((Z)z); }
double cimag(double _Complex z) { return (double)e_cimag((Z)z); }
long double cimagl(long double _Complex z) { return (long double)e_cimag((Z)z); }
float _Complex cacosf(float _Complex z) { return (float _Complex)e_cacos((Z)z); }
double _Complex cacos(double _Complex z) { return (double _Complex)e_cacos((Z)z); }
long double _Complex cacosl(long double _Complex z) { return (long double _Complex)e_cacos((Z)z); }
float _Complex cacoshf(float _Complex z) { return (float _Complex)e_cacosh((Z)z); }
double _Complex cacosh(double _Complex z) { return (double _Complex)e_cacosh((Z)z); }
long double _Complex cacoshl(long double _Complex z) { return (long double _Complex)e_cacosh((Z)z); }
float _Complex casinf(float _Complex z) { return (float _Complex)e_casin((Z)z); }
double _Complex casin(double _Complex z) { return (double _Complex)e_casin((Z)z); }
long double _Complex casinl(long double _Complex z) { return (long double _Complex)e_casin((Z)z); }
float _Complex casinhf(float _Complex z) { return (float _Complex)e_casinh((Z)z); }
double _Complex casinh(double _Complex z) { return (double _Complex)e_casinh((Z)z); }
long double _Complex casinhl(long double _Complex z) { return (long double _Complex)e_casinh((Z)z); }
float _Complex catanf(float _Complex z) { return (float _Complex)e_catan((Z)z); }
double _Complex catan(double _Complex z) { return (double _Complex)e_catan((Z)z); }
long double _Complex catanl(long double _Complex z) { return (long double _Complex)e_catan((Z)z); }
float _Complex catanhf(float _Complex z) { return (float _Complex)e_catanh((Z)z); }
double _Complex catanh(double _Complex z) { return (double _Complex)e_catanh((Z)z); }
long double _Complex catanhl(long double _Complex z) { return (long double _Complex)e_catanh((Z)z); }
float _Complex ccosf(float _Complex z) { return (float _Complex)e_ccos((Z)z); }
double _Complex ccos(double _Complex z) { return (double _Complex)e_ccos((Z)z); }
long double _Complex ccosl(long double _Complex z) { return (long double _Complex)e_ccos((Z)z); }
float _Complex ccoshf(float _Complex z) { return (float _Complex)e_ccosh((Z)z); }
double _Complex ccosh(double _Complex z) { return (double _Complex)e_ccosh((Z)z); }
long double _Complex ccoshl(long double _Complex z) { return (long double _Complex)e_ccosh((Z)z); }
float _Complex cexpf(float _Complex z) { return (float _Complex)e_cexp((Z)z); }
double _Complex cexp(double _Complex z) { return (double _Complex)e_cexp((Z)z); }
long double _Complex cexpl(long double _Complex z) { return (long double _Complex)e_cexp((Z)z); }
float _Complex clogf(float _Complex z) { return (float _Complex)e_clog((Z)z); }
double _Complex clog(double _Complex z) { return (double _Complex)e_clog((Z)z); }
long double _Complex clogl(long double _Complex z) { return (long double _Complex)e_clog((Z)z); }
float _Complex conjf(float _Complex z) { return (float _Complex)e_conj((Z)z); }
double _Complex conj(double _Complex z) { return (double _Complex)e_conj((Z)z); }
long double _Complex conjl(long double _Complex z) { return (long double _Complex)e_conj((Z)z); }
float _Complex cprojf(float _Complex z) { return (float _Complex)e_cproj((Z)z); }
double _Complex cproj(double _Complex z) { return (double _Complex)e_cproj((Z)z); }
long double _Complex cprojl(long double _Complex z) { return (long double _Complex)e_cproj((Z)z); }
float _Complex csinf(float _Complex z) { return (float _Complex)e_csin((Z)z); }
double _Complex csin(double _Complex z) { return (double _Complex)e_csin((Z)z); }
long double _Complex csinl(long double _Complex z) { return (long double _Complex)e_csin((Z)z); }
float _Complex csinhf(float _Complex z) { return (float _Complex)e_csinh((Z)z); }
double _Complex csinh(double _Complex z) { return (double _Complex)e_csinh((Z)z); }
long double _Complex csinhl(long double _Complex z) { return (long double _Complex)e_csinh((Z)z); }
float _Complex csqrtf(float _Complex z) { return (float _Complex)e_csqrt((Z)z); }
double _Complex csqrt(double _Complex z) { return (double _Complex)e_csqrt((Z)z); }
long double _Complex csqrtl(long double _Complex z) { return (long double _Complex)e_csqrt((Z)z); }
float _Complex ctanf(float _Complex z) { return (float _Complex)e_ctan((Z)z); }
double _Complex ctan(double _Complex z) { return (double _Complex)e_ctan((Z)z); }
long double _Complex ctanl(long double _Complex z) { return (long double _Complex)e_ctan((Z)z); }
float _Complex ctanhf(float _Complex z) { return (float _Complex)e_ctanh((Z)z); }
double _Complex ctanh(double _Complex z) { return (double _Complex)e_ctanh((Z)z); }
long double _Complex ctanhl(long double _Complex z) { return (long double _Complex)e_ctanh((Z)z); }
float _Complex cpowf(float _Complex a, float _Complex b) { return (float _Complex)e_cpow((Z)a, (Z)b); }
double _Complex cpow(double _Complex a, double _Complex b) { return (double _Complex)e_cpow((Z)a, (Z)b); }
long double _Complex cpowl(long double _Complex a, long double _Complex b) { return (long double _Complex)e_cpow((Z)a, (Z)b); }
