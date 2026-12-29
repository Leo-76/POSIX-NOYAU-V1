/* pwait [-ov] [-t delai] pid... : attend la fin de processus qui ne sont pas forcement des fils.
   Le noyau n'avertit que le pere : la table des processus est relue 20 fois par seconde. */
#include "libc.h"

#define NB 128

static int vivant(int pid)
{
    static struct procinfo t[NB];
    long n = syscall(SYS_procliste, (long)t, NB, 0);
    for (long i = 0; i < n; i++) if (t[i].pid == pid) return !t[i].zombie;
    return 0;
}

static int usage(void) { dprintf(2, "usage: pwait [-ov] [-t delai[s|m|h]] pid...\n"); return 1; }

int main(int ac, char **av)
{
    int un = 0, bavard = 0, c;
    double delai = -1;
    while ((c = getopt(ac, av, "ovt:")) != -1) {
        if (c == 'o') un = 1;
        else if (c == 'v') bavard = 1;
        else if (c == 't') {
            char *f;
            delai = strtod(optarg, &f);
            if (f == optarg || delai < 0) return usage();
            if (!strcmp(f, "m")) delai *= 60;
            else if (!strcmp(f, "h")) delai *= 3600;
            else if (*f && strcmp(f, "s")) return usage();
        } else return usage();
    }
    int n = ac - optind, restent = 0;
    if (n < 1 || n > NB) return usage();
    int pid[NB];
    for (int i = 0; i < n; i++) {
        char *f;
        pid[i] = (int)strtol(av[optind + i], &f, 10);
        if (*f || pid[i] <= 0 || pid[i] == getpid()) return usage();
        if (vivant(pid[i])) restent++;
        else dprintf(2, "pwait: %d : pas de processus\n", pid[i]), pid[i] = 0;
    }
    if (!restent) return 1;
    struct timespec t0, t;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (;;) {
        for (int i = 0; i < n; i++)
            if (pid[i] && !vivant(pid[i])) {
                if (bavard) printf("%d : termine\n", pid[i]);
                pid[i] = 0; restent--;
                if (un) return 0;
            }
        if (!restent) return 0;
        clock_gettime(CLOCK_MONOTONIC, &t);
        if (delai >= 0 && t.tv_sec - t0.tv_sec + (t.tv_nsec - t0.tv_nsec) / 1e9 >= delai) return 124;
        usleep(50000);
    }
}
