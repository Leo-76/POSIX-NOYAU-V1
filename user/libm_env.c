/* environnement flottant : les indicateurs et l'arrondi de x87 (long double) et de SSE (float, double) */
#include <fenv.h>

const fenv_t __fenv_depart = { { 0x037f, 0, 0, 0, 0xffff }, 0x1f80 };
static unsigned mxcsr(void) { unsigned m; __asm__ volatile("stmxcsr %0" : "=m"(m)); return m; }
static void pose_mxcsr(unsigned m) { __asm__ volatile("ldmxcsr %0" :: "m"(m)); }
static void env_x87(unsigned short *e) { __asm__ volatile("fnstenv %0; fldenv %0" : "+m"(*(unsigned short (*)[14])e)); }
static void pose_x87(const unsigned short *e) { __asm__ volatile("fldenv %0" :: "m"(*(const unsigned short (*)[14])e)); }

int fetestexcept(int x)
{
    unsigned short s;
    __asm__ volatile("fnstsw %0" : "=a"(s));
    return (s | mxcsr()) & x & FE_ALL_EXCEPT;
}
int feclearexcept(int x)
{
    unsigned short e[14];
    x &= FE_ALL_EXCEPT;
    env_x87(e); e[2] &= ~x; pose_x87(e);       /* mot d'etat */
    pose_mxcsr(mxcsr() & ~x);
    return 0;
}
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
int fegetexceptflag(fexcept_t *f, int x) { *f = (fexcept_t)fetestexcept(x); return 0; }
int fesetexceptflag(const fexcept_t *f, int x)
{
    feclearexcept(x);
    pose_mxcsr(mxcsr() | (*f & x & FE_ALL_EXCEPT));     /* sans declencher de piege */
    return 0;
}
int fegetround(void) { return (mxcsr() >> 13 & 3) << 10; }
int fesetround(int r)
{
    if (r & ~0xc00) return -1;
    unsigned short c;
    __asm__ volatile("fnstcw %0" : "=m"(c));
    c = (c & ~0xc00) | r;
    __asm__ volatile("fldcw %0" :: "m"(c));
    pose_mxcsr((mxcsr() & ~0x6000u) | (unsigned)r << 3);
    return 0;
}
int fegetenv(fenv_t *e) { env_x87(e->x87); e->mxcsr = mxcsr(); return 0; }
/* fldenv lit seulement, mais QEMU exige la page ecrivable : passer par une copie (FE_DFL_ENV est constant) */
int fesetenv(const fenv_t *e) { fenv_t c = *e; pose_x87(c.x87); pose_mxcsr(c.mxcsr); return 0; }
int feholdexcept(fenv_t *e)
{
    fegetenv(e);
    feclearexcept(FE_ALL_EXCEPT);
    pose_mxcsr(mxcsr() | 0x1f80);                       /* pas de piege */
    return 0;
}
int feupdateenv(const fenv_t *e)
{
    int leve = fetestexcept(FE_ALL_EXCEPT);
    fesetenv(e);
    return feraiseexcept(leve);
}
