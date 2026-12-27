int feraiseexcept(int x)
{
    volatile float a, b;
    if (x & FE_INVALID) { a = 0; b = a / a; }
    if (x & FE_DIVBYZERO) { a = 0; b = 1 / a; }
    if (x & FE_OVERFLOW) { a = __FLT_MAX__; b = a * a; }
    if (x & FE_UNDERFLOW) { a = __FLT_MIN__; b = a * a; }
    if (x & FE_INEXACT) { a = 3; b = 1 / a; }
    return 0;
}
