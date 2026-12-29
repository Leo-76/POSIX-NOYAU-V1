/* les operations sur les complexes que c17 compile en appels. op : 0 +, 1 -, 2 *, 3 /, 4 oppose.
   Le produit et le quotient ne traitent pas a part les infinis. */
#define AIDE_MAKE(nom, T) T _Complex nom(T a, T b) { return __builtin_complex(a, b); }
#define AIDE_DE(nom, T, S) T _Complex nom(S _Complex z) { return __builtin_complex((T)__real__ z, (T)__imag__ z); }
#define AIDE_OP(nom, egal, T) \
    T _Complex nom(T _Complex x, T _Complex y, int op) \
    { \
        T a = __real__ x, b = __imag__ x, c = __real__ y, d = __imag__ y, r, q; \
        if (op == 0) return __builtin_complex(a + c, b + d); \
        if (op == 1) return __builtin_complex(a - c, b - d); \
        if (op == 2) return __builtin_complex(a * c - b * d, a * d + b * c); \
        if (op == 4) return __builtin_complex(-a, -b); \
        if (__builtin_fabsl(c) >= __builtin_fabsl(d)) { r = d / c; q = c + d * r; return __builtin_complex((a + b * r) / q, (b - a * r) / q); } \
        r = c / d; q = c * r + d; \
        return __builtin_complex((a * r + b) / q, (b * r - a) / q); \
    } \
    int egal(T _Complex x, T _Complex y) { return __real__ x == __real__ y && __imag__ x == __imag__ y; }
AIDE_MAKE(__c17_cf, float)
AIDE_MAKE(__c17_z, double)
AIDE_MAKE(__c17_x, long double)
AIDE_DE(__c17_cf_de_z, float, double)
AIDE_DE(__c17_cf_de_x, float, long double)
AIDE_DE(__c17_z_de_cf, double, float)
AIDE_DE(__c17_z_de_x, double, long double)
AIDE_DE(__c17_x_de_cf, long double, float)
AIDE_DE(__c17_x_de_z, long double, double)
AIDE_OP(__c17_zop, __c17_zeg, double)
AIDE_OP(__c17_xop, __c17_xeg, long double)
