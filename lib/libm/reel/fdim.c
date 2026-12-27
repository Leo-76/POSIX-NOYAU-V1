BINAIRE(copysign, __builtin_copysignl(x, y))
BINAIRE(fmax, __builtin_isnan(x) ? y : __builtin_isnan(y) ? x : __builtin_isgreater(x, y) || (x == y && __builtin_signbitl(y)) ? x : y)
BINAIRE(fmin, __builtin_isnan(x) ? y : __builtin_isnan(y) ? x : __builtin_isless(x, y) || (x == y && __builtin_signbitl(x)) ? x : y)
float fdimf(float x, float y) { if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y; float r = x > y ? x - y : 0; if (__builtin_isinf(r) && __builtin_isfinite(x) && __builtin_isfinite(y)) errno = ERANGE; return r; }
double fdim(double x, double y) { if (__builtin_isnan(x) || __builtin_isnan(y)) return x + y; double r = x > y ? x - y : 0; if (__builtin_isinf(r) && __builtin_isfinite(x) && __builtin_isfinite(y)) errno = ERANGE; return r; }
