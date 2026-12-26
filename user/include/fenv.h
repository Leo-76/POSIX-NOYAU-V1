#ifndef FENV_H
#define FENV_H
typedef unsigned short fexcept_t;
typedef struct { unsigned short x87[14]; unsigned mxcsr; } fenv_t;
#define FE_INVALID   1
#define FE_DIVBYZERO 4
#define FE_OVERFLOW  8
#define FE_UNDERFLOW 16
#define FE_INEXACT   32
#define FE_ALL_EXCEPT 61
#define FE_TONEAREST  0
#define FE_DOWNWARD   0x400
#define FE_UPWARD     0x800
#define FE_TOWARDZERO 0xc00
extern const fenv_t __fenv_depart;
#define FE_DFL_ENV (&__fenv_depart)
int feclearexcept(int), feraiseexcept(int), fetestexcept(int);
int fegetexceptflag(fexcept_t *, int), fesetexceptflag(const fexcept_t *, int);
int fegetround(void), fesetround(int);
int fegetenv(fenv_t *), fesetenv(const fenv_t *), feholdexcept(fenv_t *), feupdateenv(const fenv_t *);
#endif
