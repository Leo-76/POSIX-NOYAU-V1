/* appels systeme, arguments variables, plusieurs fichiers, setjmp, signaux */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <setjmp.h>
#include <signal.h>
#include <pthread.h>
#include <sys/wait.h>
#include "verifie.h"
#include "autre.h"
static volatile sig_atomic_t recu;
static void note(int s) { recu = s; }
static long total(int n, ...)
{
    va_list a, b; long s = 0;
    va_start(a, n); va_copy(b, a);
    for (int i = 0; i < n; i++) s += va_arg(a, int);
    for (int i = 0; i < n; i++) s += va_arg(b, int);
    va_end(a); va_end(b);
    return s;
}
static void forme(char *t, size_t n, const char *f, ...) { va_list a; va_start(a, f); vsnprintf(t, n, f, a); va_end(a); }
static int sept(int a, int b, int c, int d, int e, int f, int g, ...)
{
    va_list x; va_start(x, g);
    int h = va_arg(x, int); va_end(x);
    return g * 10 + h + a + f;
}
static jmp_buf retour;
static void saute(void) { longjmp(retour, 5); }
static void *fil(void *p) { return (char *)p + 1; }
int main(void)
{
    VERIFIE(total(10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10) == 110 && total(0) == 0);
    VERIFIE(sept(1, 2, 3, 4, 5, 6, 7, 8) == 85);
    char t[64]; forme(t, sizeof t, "%d %d %d %d %d %d %s", 1, 2, 3, 4, 5, 6, "fin"); VERIFIE(!strcmp(t, "1 2 3 4 5 6 fin"));
    int r = setjmp(retour); if (!r) saute(); VERIFIE(r == 5);
    if ((r = setjmp(retour)) == 0) saute();
    volatile int passes = 0;
    int k = 100 + (setjmp(retour) + 1) * 2;
    if (++passes < 3) saute();
    VERIFIE(r == 5 && passes == 3 && k == 112);
    signal(SIGUSR1, note); raise(SIGUSR1); VERIFIE(recu == SIGUSR1);
    int tube[2], etat; VERIFIE(pipe(tube) == 0);
    fflush(stdout);
    pid_t p = fork();
    if (!p) { write(tube[1], "fils", 5); _exit(3); }
    char lu[8] = { 0 }; VERIFIE(read(tube[0], lu, sizeof lu) == 5 && !strcmp(lu, "fils"));
    VERIFIE(waitpid(p, &etat, 0) == p && WIFEXITED(etat) && WEXITSTATUS(etat) == 3);
    pthread_t h; void *res; VERIFIE(!pthread_create(&h, 0, fil, t) && !pthread_join(h, &res) && res == t + 1);
    VERIFIE(autre_fonction(4) == 16 && autre_globale == 9 && autre_nom()[0] == 'a');
    FILE *f = fopen("/tmp/c17.txt", "w+"); fprintf(f, "%d\n", 1234); rewind(f); int v = 0; VERIFIE(fscanf(f, "%d", &v) == 1 && v == 1234); fclose(f);
    return BILAN();
}
