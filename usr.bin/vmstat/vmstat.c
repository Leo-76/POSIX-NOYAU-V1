/* vmstat [-c nombre] [-w secondes] : processus, memoire libre, secteurs de disque et part du
   processeur (utilisateur, noyau, repos). La premiere ligne compte depuis le demarrage. */
#include <libc.h>
#include <compta.h>

int main(int ac, char **av)
{
    int c, fois = 0, attente = 0;
    while ((c = getopt(ac, av, "c:w:")) != -1) {
        if (c == 'c') fois = atoi(optarg);
        else if (c == 'w') attente = atoi(optarg);
        else goto usage;
    }
    if (optind != ac || fois < 0 || attente < 0) goto usage;
    if (!fois) fois = attente ? -1 : 1;
    if (!attente) attente = 1;
    struct etat_machine e, a = { 0 };
    long page = sysconf(_SC_PAGESIZE) / 1024;
    puts("procs fils   libre(Ko)     lus  ecrits  us  sy  id");
    for (int i = 0; fois < 0 || i < fois; i++) {
        if (i) sleep(attente);
        if (syscall(SYS_etat, (long)&e, 0, 0)) { perror("vmstat"); return 1; }
        unsigned long t = e.tics - a.tics;
        if (!t) t = 1;
        printf("%5lu %4lu %11lu %7lu %7lu %3lu %3lu %3lu\n", e.processus, e.fils, e.pages_libres * page, e.lus - a.lus,
               e.ecrits - a.ecrits, (e.utilisateur - a.utilisateur) * 100 / t, (e.noyau - a.noyau) * 100 / t,
               (e.repos - a.repos) * 100 / t);
        fflush(stdout);
        a = e;
    }
    return 0;
usage:
    dprintf(2, "usage: vmstat [-c nombre] [-w secondes]\n");
    return 2;
}
