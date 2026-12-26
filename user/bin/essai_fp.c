/* essais des nombres a virgule : contexte (fils, fork, signaux, exec), conversions, fonctions */
#include <libc.h>
#include <pthread.h>
#include <math.h>
#include <fenv.h>
#include <complex.h>
#include <float.h>
#include <sched.h>
#include <wchar.h>

static int fautes, nombre;
#define V(c) do { nombre++; if (!(c)) { printf("ECHEC essai_fp ligne %d (errno %d)\n", __LINE__, errno); fautes++; } } while (0)
static int pres(long double a, long double b) { return fabsl(a - b) <= 4 * DBL_EPSILON * (fabsl(b) > 1 ? fabsl(b) : 1); }

/* des registres SSE et x87 charges d'une valeur propre a l'appelant, relus apres un long calcul */
static int tient(int qui)
{
    double x = qui + 0.25, lu; long double y = qui + 0.125L, lu2;
    __asm__ volatile("movsd %0, %%xmm7" :: "m"(x) : "xmm7");
    __asm__ volatile("fldt %0" :: "m"(y));
    for (volatile long i = 0; i < 3000000; i++) { }
    sched_yield();
    for (volatile long i = 0; i < 3000000; i++) { }
    __asm__ volatile("movsd %%xmm7, %0" : "=m"(lu));
    __asm__ volatile("fstpt %0" : "=m"(lu2));
    return lu == x && lu2 == y;
}
static void *fil(void *a)
{
    int q = (int)(long)a, bon = fegetround() == FE_UPWARD;      /* herite du createur */
    fesetround(q & 1 ? FE_DOWNWARD : FE_TOWARDZERO);
    for (int i = 0; i < 4; i++) bon &= tient(q * 10 + i);
    bon &= fegetround() == (q & 1 ? FE_DOWNWARD : FE_TOWARDZERO);
    return (void *)(long)bon;
}
static volatile int recu;
static void gestionnaire(int s)
{
    double z = 123.5; long double w = 7;
    recu = fegetround() == FE_TONEAREST ? 1 : 2;                /* le gestionnaire part d'un etat neuf */
    __asm__ volatile("movsd %0, %%xmm7" :: "m"(z) : "xmm7");
    __asm__ volatile("fldt %0; fstp %%st(0)" :: "m"(w));
    fesetround(FE_DOWNWARD);
}
static void contexte(void)
{
    pthread_t t[3]; void *r;
    fesetround(FE_UPWARD);
    for (long i = 0; i < 3; i++) pthread_create(&t[i], NULL, fil, (void *)i);
    for (int i = 0; i < 3; i++) { pthread_join(t[i], &r); V(r); }
    V(fegetround() == FE_UPWARD);
    pid_t p = fork();
    if (!p) { int bon = fegetround() == FE_UPWARD; for (int i = 0; i < 4; i++) bon &= tient(100 + i); _exit(!bon); }
    for (int i = 0; i < 4; i++) V(tient(200 + i));
    int st; waitpid(p, &st, 0); V(WIFEXITED(st) && !WEXITSTATUS(st));
    signal(SIGUSR1, gestionnaire);
    double x = 42.5, lu;
    long double y = 3.5L, lu2;
    __asm__ volatile("movsd %0, %%xmm7" :: "m"(x) : "xmm7");
    __asm__ volatile("fldt %0" :: "m"(y));
    kill(getpid(), SIGUSR1);
    __asm__ volatile("movsd %%xmm7, %0" : "=m"(lu));
    __asm__ volatile("fstpt %0" : "=m"(lu2));
    V(recu == 1 && lu == x && lu2 == y && fegetround() == FE_UPWARD);
    /* exec rend l'arrondi par defaut */
    p = fork();
    if (!p) { execl("/bin/essai_fp", "essai_fp", "exec", (char *)0); _exit(9); }
    waitpid(p, &st, 0); V(WIFEXITED(st) && !WEXITSTATUS(st));
    fesetround(FE_TONEAREST);
}
static void conversions(void)
{
    char b[400];
#define P(f, v, att) do { snprintf(b, sizeof b, f, v); V(!strcmp(b, att)); } while (0)
    P("%f", 3.14159265, "3.141593"); P("%.2f|", 2.675, "2.67|"); P("%.0f", 2.5, "2"); P("%.0f", 3.5, "4");
    P("%e", 12345.678, "1.234568e+04"); P("%g", 0.0001, "0.0001"); P("%g", 0.00001, "1e-05"); P("%g", 100.0, "100");
    P("%#g", 1.0, "1.00000"); P("%+08.3f", 3.5, "+003.500"); P("%-8.1f|", -0.0, "-0.0    |");
    P("%.20f", 0.1, "0.10000000000000000555"); P("%.17g", 1e23, "9.9999999999999992e+22");
    P("%a", 1.0, "0x1p+0"); P("%A", -0.1, "-0X1.999999999999AP-4"); P("%.3Lf", 2.0L / 3, "0.667");
    P("%f", INFINITY, "inf"); P("%E", -NAN, "-NAN"); P("%.0f", 1e22, "10000000000000000000000");
    char *fin;
    V(strtod("1.5e3xyz", &fin) == 1500 && !strcmp(fin, "xyz"));
    V(strtod("0x1.8p1", NULL) == 3 && strtod(" -inf", NULL) == -INFINITY && isnan(strtod("nan(1)", NULL)));
    V(strtod("9007199254740993", NULL) == 9007199254740992.0 && strtod("9007199254740995", NULL) == 9007199254740996.0);
    errno = 0; V(strtod("1e400", NULL) == HUGE_VAL && errno == ERANGE);
    errno = 0; V(strtod("1e-400", NULL) == 0 && errno == ERANGE);
    V(strtof("0.1", NULL) == 0.1f && strtold("0.1", NULL) == 0.1L && atof("2.5") == 2.5);
    V(wcstod(L"2.5z", NULL) == 2.5);
    float f; double d; long double l;
    V(sscanf("1.5 -2e2 0x1p-2", "%f %lf %Lf", &f, &d, &l) == 3 && f == 1.5f && d == -200 && l == 0.25L);
    V(sscanf("abc", "%lf", &d) == 0);
    V(difftime(100, 40) == 60.0);
    clockid_t h; struct timespec r = { 7, 0 }, lu;
    V(!clock_getcpuclockid(0, &h) && !clock_settime(h, &r) && !clock_gettime(h, &lu) && lu.tv_sec == 7);
}
static void fonctions(void)
{
    volatile double un = 1, zero = 0, deux = 2;
    V(pres(sqrt(deux), M_SQRT2) && pres(exp(un), M_E) && pres(log(deux), M_LN2) && pow(deux, 10) == 1024);
    V(pres(sin(M_PI / 6), 0.5) && pres(cos(M_PI), -1) && pres(atan2(un, un), M_PI_4) && pres(sin(1e22), -0.8522008497671888));
    V(pres(cbrt(27), 3) && pres(hypot(3, 4), 5) && pres(tgamma(0.5), 1.7724538509055160) && pres(lgamma(10), 12.801827480081469));
    V(pres(erf(un), 0.8427007929497149) && pres(erfc(deux), 0.004677734981047266) && pres(j0(un), 0.7651976865579666) && pres(y0(un), 0.0882569642156770));
    V(floor(-1.5) == -2 && ceil(-1.5) == -1 && trunc(-1.5) == -1 && round(-2.5) == -3 && rint(2.5) == 2 && lround(2.5) == 3);
    V(fmod(7.5, 2) == 1.5 && remainder(7.5, 2) == -0.5 && fma(0.1, 10, -1) == 0x1p-54);
    int e; double ent;
    V(frexp(8, &e) == 0.5 && e == 4 && ldexp(0.5, 4) == 8 && ilogb(8.0) == 3 && modf(2.75, &ent) == 0.75 && ent == 2);
    V(nextafter(1, 2) == 1 + DBL_EPSILON && copysign(2, -zero) == -2 && fmax(NAN, 1) == 1);
    V(sqrtf(9.f) == 3.f && sqrtl(16.L) == 4.L && expf(0) == 1.f);
    V(isnan(zero / zero) && isinf(un / zero) && signbit(-zero) && fpclassify(DBL_MIN / 4) == FP_SUBNORMAL);
    errno = 0; V(isnan(sqrt(-un)) && errno == EDOM);
    errno = 0; V(isinf(exp(1000 * un)) && errno == ERANGE);
    errno = 0; V(log(zero) == -INFINITY && errno == ERANGE);
    feclearexcept(FE_ALL_EXCEPT); volatile double r = un / zero; V(fetestexcept(FE_DIVBYZERO | FE_INVALID) == FE_DIVBYZERO);
    feclearexcept(FE_ALL_EXCEPT); r = log(-un); V(fetestexcept(FE_INVALID));
    fenv_t env; V(!feholdexcept(&env) && !fetestexcept(FE_ALL_EXCEPT) && !feupdateenv(&env));
    fesetround(FE_UPWARD); V(un / 3 * 3 >= 1 && FLT_ROUNDS == 2); fesetenv(FE_DFL_ENV); V(fegetround() == FE_TONEAREST);
    double complex z = 3 + 4 * I, w = (1 + 2 * I) * (3 - I), q = w / (3 - I);
    V(cabs(z) == 5 && creal(w) == 5 && cimag(w) == 5 && pres(creal(q), 1) && pres(cimag(q), 2));
    V(pres(creal(csqrt(-4 + 0 * I)), 0) && pres(cimag(csqrt(-4 + 0 * I)), 2) && pres(creal(cexp(I * M_PI)), -1));
}
int main(int ac, char **av)
{
    if (ac > 1) return fegetround() != FE_TONEAREST;
    alarm(60);
    contexte();
    conversions();
    fonctions();
    printf("essai_fp : %d/%d\n", nombre - fautes, nombre);
    return fautes != 0;
}
