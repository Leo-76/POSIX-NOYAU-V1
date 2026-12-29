/* limits [-SH] : les limites de ressources du processus.
   limits [-t s] [-f octets] [-n fichiers] [-v octets] commande... : la commande avec ces limites. */
#include <libc.h>
#include <sys/resource.h>

static const struct { int r; char o; const char *nom, *unite; } t[] = {
    { RLIMIT_CPU, 't', "temps processeur", "s" }, { RLIMIT_FSIZE, 'f', "taille d'un fichier", "octets" },
    { RLIMIT_DATA, 'd', "donnees", "octets" }, { RLIMIT_STACK, 's', "pile", "octets" },
    { RLIMIT_CORE, 'c', "image memoire", "octets" }, { RLIMIT_NOFILE, 'n', "fichiers ouverts", "" },
    { RLIMIT_AS, 'v', "espace d'adresses", "octets" } };

int main(int ac, char **av)
{
    int c, dure = 0, poses = 0;
    while ((c = getopt(ac, av, "SHt:f:d:s:c:n:v:")) != -1) {
        if (c == 'S' || c == 'H') { dure = c == 'H'; continue; }
        int i = 0;
        while (i < 7 && t[i].o != c) i++;
        if (i == 7 || !isdigit((unsigned char)*optarg)) goto usage;
        char *f;
        unsigned long v = strtoul(optarg, &f, 10);
        struct rlimit l;
        if (*f) goto usage;
        if (getrlimit(t[i].r, &l)) { perror("limits"); return 1; }
        l.rlim_cur = v;
        if (setrlimit(t[i].r, &l)) { perror("limits"); return 1; }
        poses++;
    }
    if (optind < ac) {
        execvp(av[optind], av + optind);
        perror(av[optind]);
        return 127;
    }
    if (poses) goto usage;
    for (int i = 0; i < 7; i++) {
        struct rlimit l;
        if (getrlimit(t[i].r, &l)) continue;
        unsigned long v = dure ? l.rlim_max : l.rlim_cur;
        printf("-%c %-20s ", t[i].o, t[i].nom);
        if (v == (unsigned long)RLIM_INFINITY) puts("sans limite");
        else printf("%lu %s\n", v, t[i].unite);
    }
    return 0;
usage:
    dprintf(2, "usage: limits [-SH] [-t|-f|-d|-s|-c|-n|-v valeur]... [commande [argument...]]\n");
    return 2;
}
