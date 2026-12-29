/* top [-b] [-n rafraichissements] [-d secondes] [-s lignes] : les processus qui emploient le plus le
   processeur, la memoire libre et la charge. q quitte. -b : sans effacer l'ecran ni lire le clavier.
   Le noyau ne donne que le nom et le temps des processus : pas de memoire par processus. */
#include "libc.h"
#include <poll.h>

#define NB 128

static struct termios avant;
static int brut;
static void rends(void) { if (brut) tcsetattr(0, TCSAFLUSH, &avant), brut = 0; }
static void sortir(int s) { rends(); _exit(0); }

static struct ligne { struct procinfo p; unsigned long pendant; } l[NB];

static int compare(const void *a, const void *b)
{
    const struct ligne *x = a, *y = b;
    if (x->pendant != y->pendant) return x->pendant < y->pendant ? 1 : -1;
    if (x->p.temps != y->p.temps) return x->p.temps < y->p.temps ? 1 : -1;
    return x->p.pid - y->p.pid;
}

static long lire(struct procinfo *t) { return syscall(SYS_procliste, (long)t, NB, 0); }

int main(int ac, char **av)
{
    int lot = 0, c;
    long fois = -1, delai = 2, lignes = 0;
    while ((c = getopt(ac, av, "bn:d:s:")) != -1) {
        char *f = "";
        long v = c != 'b' && c != '?' ? strtol(optarg, &f, 10) : 0;
        if (c == '?' || *f || v < 0) goto usage;
        if (c == 'b') lot = 1;
        else if (c == 'n') fois = v;
        else if (c == 'd') delai = v;
        else lignes = v;
    }
    if (optind != ac || !delai) goto usage;
    if (!isatty(1)) lot = 1;
    if (lot && fois < 0) fois = 1;
    if (!lot && !tcgetattr(0, &avant)) {
        struct termios b = avant;
        b.c_lflag &= ~(ICANON | ECHO);
        b.c_cc[VMIN] = 1; b.c_cc[VTIME] = 0;
        brut = 1;
        signal(SIGINT, sortir); signal(SIGTERM, sortir);
        tcsetattr(0, TCSANOW, &b);
    }
    static struct procinfo ancien[NB], neuf[NB];
    long na = lire(ancien);
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    usleep(200000);                               /* un premier intervalle court */
    for (long i = 0; fois < 0 || i < fois; i++) {
        if (i) {
            if (brut) {
                struct pollfd p = { 0, POLLIN, 0 };
                char k;
                if (poll(&p, 1, delai * 1000) > 0 && (read(0, &k, 1) != 1 || k == 'q')) break;
            } else sleep(delai);
        }
        long n = lire(neuf);
        if (n < 0) { rends(); perror("top"); return 1; }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        long ecoule = (t1.tv_sec - t0.tv_sec) * 100 + (t1.tv_nsec - t0.tv_nsec) / 10000000;   /* en centiemes, comme les temps */
        if (ecoule < 1) ecoule = 1;
        unsigned long total = 0;
        for (long k = 0; k < n; k++) {
            l[k].p = neuf[k];
            l[k].pendant = 0;
            for (long j = 0; j < na; j++)
                if (ancien[j].pid == neuf[k].pid && neuf[k].temps >= ancien[j].temps) l[k].pendant = neuf[k].temps - ancien[j].temps;
            total += l[k].pendant;
        }
        memcpy(ancien, neuf, sizeof neuf); na = n; t0 = t1;
        qsort(l, n, sizeof *l, compare);
        struct meminfo m;
        double charge[3] = { 0, 0, 0 };
        getloadavg(charge, 3);
        if (syscall(SYS_meminfo, (long)&m, 0, 0)) memset(&m, 0, sizeof m);
        struct winsize w = { 24, 80, 0, 0 };
        if (!lot) tcgetwinsize(1, &w), printf("\033[H\033[2J");
        long max = lignes ? lignes : !lot ? (w.ws_row > 7 ? w.ws_row - 6 : 18) : NB;
        time_t h = time(NULL);
        char d[16];
        strftime(d, sizeof d, "%H:%M:%S", localtime(&h));
        long up = t1.tv_sec / 60;
        printf("top - %s, en marche %ld:%02ld, charge : %.2f, %.2f, %.2f\n", d, up / 60, up % 60, charge[0], charge[1], charge[2]);
        unsigned long pc = total * 100 / ecoule;
        printf("%ld processus, processeur %lu %%, memoire libre %lu Ko sur %lu Ko\n\n", n, pc > 100 ? 100 : pc, m.pages_libres * 4, m.pages_totales * 4);
        printf("  PID UTILISATEUR  E  %%CPU     TEMPS COMMANDE\n");
        for (long k = 0; k < n && k < max; k++) {
            struct passwd *u = getpwuid(l[k].p.uid);
            unsigned long s = l[k].p.temps / 100, x = l[k].pendant * 1000 / ecoule;
            if (x > 1000) x = 1000;
            printf("%5d %-12.12s %c %3lu.%lu %6lu:%02lu %s\n", l[k].p.pid, u ? u->pw_name : "?",
                   l[k].p.zombie ? 'Z' : l[k].p.pid == getpid() ? 'R' : 'S', x / 10, x % 10, s / 60, s % 60, l[k].p.nom);
        }
        fflush(stdout);
    }
    rends();
    return 0;
usage:
    dprintf(2, "usage: top [-b] [-n rafraichissements] [-d secondes] [-s lignes]\n");
    return 1;
}
