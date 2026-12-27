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
