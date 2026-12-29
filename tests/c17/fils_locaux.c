/* _Thread_local : une variable par fil */
#include <pthread.h>
#include <errno.h>
#include <threads.h>
#include "verifie.h"
struct p { int a; char c; long l; };
static _Thread_local int compteur = 5;
_Thread_local long total;                     /* externe, mise a zero */
static thread_local struct p s = { 7, 'x', 9 };
static _Thread_local char tampon[100];
static _Thread_local const char *nom = "depart";
static int commun;
static _Thread_local int *adr = &commun;
extern _Thread_local int autre;
_Thread_local int autre = 41;
static int suivant(void) { static _Thread_local int n; return ++n; }
static int *des_fils[4];
static void *travail(void *arg)
{
    long k = (long)arg;
    int bon = compteur == 5 && total == 0 && s.a == 7 && s.c == 'x' && s.l == 9 && !tampon[99] && autre == 41 && adr == &commun && nom[0] == 'd';
    for (int i = 0; i < 1000; i++) { compteur += k; total += i; tampon[i % 100] = k; suivant(); }
    s.a = k; errno = k;
    des_fils[k - 1] = &compteur;
    bon &= compteur == 5 + 1000 * k && total == 499500 && s.a == k && tampon[99] == k && suivant() == 1001 && errno == k;
    return (void *)(long)bon;
}
static int fil_c11(void *arg) { total = 1; return *(int *)arg + (int)total; }
int main(void)
{
    thrd_t th; int v = 41, rendu = 0;
    VERIFIE(thrd_create(&th, fil_c11, &v) == thrd_success && thrd_join(th, &rendu) == thrd_success && rendu == 42);
    VERIFIE(compteur == 5 && total == 0 && s.l == 9 && autre == 41 && nom[5] == 't');
    compteur = 100; total = 3; errno = 0;
    pthread_t f[4];
    for (long i = 0; i < 4; i++) VERIFIE(!pthread_create(&f[i], 0, travail, (void *)(i + 1)));
    for (int i = 0; i < 4; i++) { void *r; VERIFIE(!pthread_join(f[i], &r) && r == (void *)1L); }
    VERIFIE(compteur == 100 && total == 3 && s.a == 7 && suivant() == 1);
    for (int i = 0; i < 4; i++) VERIFIE(des_fils[i] != &compteur);
    return BILAN();
}
