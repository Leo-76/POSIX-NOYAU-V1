/* corps commun de pgrep et pkill */
#include "regex.h"
#include "choisir.h"

static int chercher(int ac, char **av, int tue)
{
    const char *nom = tue ? "pkill" : "pgrep", *sep = "\n";
    int sig = SIGTERM, noms = 0, exact = 0, inverse = 0, recent = 0, ancien = 0, casse = 0, c;
    long uid = -1, parent = -1, groupe = -1, session = -1;
    if (tue && ac > 1 && signal_de(av[1])) { sig = signal_de(av[1]); av[1] = av[0]; av++; ac--; }
    while ((c = getopt(ac, av, tue ? "g:inos:u:vxP:" : "d:g:ilnos:u:vxP:")) != -1)
        switch (c) {
        case 'd': sep = optarg; break;
        case 'g': groupe = atoi(optarg); break;
        case 'i': casse = REG_ICASE; break;
        case 'l': noms = 1; break;
        case 'n': recent = 1; break;
        case 'o': ancien = 1; break;
        case 's': session = atoi(optarg); break;
        case 'u':
            if ((uid = numero_utilisateur(optarg)) < 0) { dprintf(2, "%s: utilisateur inconnu : %s\n", nom, optarg); return 2; }
            break;
        case 'v': inverse = 1; break;
        case 'x': exact = 1; break;
        case 'P': parent = atoi(optarg); break;
        default: goto usage;
        }
    if (ac - optind > 1 || (recent && ancien)) goto usage;
    if (ac == optind && uid < 0 && parent < 0 && groupe < 0 && session < 0) goto usage;
    regex_t re;
    int motif = ac > optind;
    if (motif && regcomp(&re, av[optind], REG_EXTENDED | casse)) { dprintf(2, "%s: motif incorrect\n", nom); return 2; }
    int n = lire_processus(), pris[NB_MAX], np = 0;
    if (n < 0) { perror(nom); return 3; }
    for (int i = 0; i < n; i++) {
        struct procinfo *p = &liste[i];
        regmatch_t m;
        int ok = (uid < 0 || p->uid == uid) && (parent < 0 || p->ppid == parent)
              && (groupe < 0 || p->pgid == groupe) && (session < 0 || p->sid == session);
        if (ok && motif)
            ok = !regexec(&re, p->nom, 1, &m, 0) && (!exact || (!m.rm_so && !p->nom[m.rm_eo]));
        if (ok != inverse) pris[np++] = i;
    }
    if ((recent || ancien) && np) {
        int choisi = pris[0];
        for (int k = 1; k < np; k++)
            if (recent ? liste[pris[k]].pid > liste[choisi].pid : liste[pris[k]].pid < liste[choisi].pid) choisi = pris[k];
        pris[0] = choisi; np = 1;
    }
    int code = np ? 0 : 1;
    for (int k = 0; k < np; k++) {
        struct procinfo *p = &liste[pris[k]];
        if (tue) { if (kill(p->pid, sig)) { perror(nom); code = 3; } continue; }
        if (k) fputs(sep, stdout);
        printf("%d", p->pid);
        if (noms) printf(" %s", p->nom);
    }
    if (!tue && np) putchar('\n');
    return code;
usage:
    dprintf(2, tue ? "usage: pkill [-signal] [-inovx] [-g groupe] [-P pere] [-s session] [-u utilisateur] motif\n"
                   : "usage: pgrep [-ilnovx] [-d sep] [-g groupe] [-P pere] [-s session] [-u utilisateur] motif\n");
    return 2;
}
