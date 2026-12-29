/* ktrace [-aid] [-f fichier] [-t points] (commande [arg...] | -p pid | -g pgid)
   ktrace -c [-d] [-t points] (-p pid | -g pgid) ; ktrace -C ; ktrace -c -f fichier
   points : c appels, r retours, n chemins, s signaux, u utrace */
#include "libc.h"
#include <sys/ktrace.h>

static int usage(void)
{
    dprintf(2, "usage: ktrace [-acCid] [-f fichier] [-t crnsu] [-p pid | -g pgid | commande [arg...]]\n");
    return 1;
}
static int echec(const char *quoi) { dprintf(2, "ktrace: %s: %s\n", quoi, strerror(errno)); return 1; }

static int points_de(const char *t)
{
    int p = 0;
    for (; *t; t++) {
        const char *ou = strchr("crnsu", *t);
        static const int bit[] = { KTRFAC_SYSCALL, KTRFAC_SYSRET, KTRFAC_NAMEI, KTRFAC_PSIG, KTRFAC_USER };
        if (!ou) return 0;
        p |= bit[ou - "crnsu"];
    }
    return p;
}

int main(int ac, char **av)
{
    const char *fichier = NULL;
    int ajoute = 0, efface = 0, tout = 0, herite = 0, desc = 0, pid = 0, points = KTRFAC_TOUS, c;
    while ((c = getopt(ac, av, "+acCidf:t:p:g:")) != -1) {
        if (c == 'a') ajoute = 1;
        else if (c == 'c') efface = 1;
        else if (c == 'C') tout = 1;
        else if (c == 'i') herite = 1;
        else if (c == 'd') desc = KTRFLAG_DESCEND;
        else if (c == 'f') fichier = optarg;
        else if (c == 't') { if (!(points = points_de(optarg))) return usage(); }
        else if (c == 'p') pid = atoi(optarg);
        else if (c == 'g') pid = -atoi(optarg);
        else return usage();
    }
    int commande = optind < ac;
    if (tout) return ktrace(NULL, KTROP_CLEAR, KTRFAC_TOUS | KTRFAC_INHERIT, -1) ? echec("arret") : 0;
    if (efface) {
        if (commande) return usage();
        if (!pid) return !fichier ? usage() : ktrace(fichier, KTROP_CLEARFILE, 0, 0) ? echec(fichier) : 0;
        return ktrace(NULL, KTROP_CLEAR | desc, points | KTRFAC_INHERIT, pid) ? echec("arret") : 0;
    }
    if (commande == (pid != 0)) return usage();
    if (!fichier) fichier = "ktrace.out";
    int fd = open(fichier, O_WRONLY | O_CREAT | (ajoute ? 0 : O_TRUNC), 0600);
    if (fd < 0) return echec(fichier);
    close(fd);
    if (herite) points |= KTRFAC_INHERIT;
    if (ktrace(fichier, KTROP_SET | desc, points, commande ? getpid() : pid)) return echec(fichier);
    if (!commande) return 0;
    execvp(av[optind], av + optind);
    int e = errno;
    ktrace(NULL, KTROP_CLEAR, KTRFAC_TOUS | KTRFAC_INHERIT, getpid());
    errno = e;
    echec(av[optind]);
    return 127;
}
