/* killall [-signal] [-qsv] [-u utilisateur] nom... : signal a tous les processus d'un nom */
#include "../choisir.h"

static int usage(void)
{
    dprintf(2, "usage: killall [-signal] [-qsv] [-u utilisateur] nom...\n");
    return 1;
}
int main(int ac, char **av)
{
    int sig = SIGTERM, muet = 0, essai = 0, montre = 0, i = 1;
    long uid = -1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (signal_de(av[i])) sig = signal_de(av[i]);
        else if (!strcmp(av[i], "-u")) {
            if (++i == ac) return usage();
            if ((uid = numero_utilisateur(av[i])) < 0) { dprintf(2, "killall: utilisateur inconnu : %s\n", av[i]); return 1; }
        } else
            for (const char *o = av[i] + 1; *o; o++) {
                if (*o == 'q') muet = 1;
                else if (*o == 's') essai = 1;
                else if (*o == 'v') montre = 1;
                else return usage();
            }
    }
    if (i == ac && uid < 0) return usage();
    int n = lire_processus(), code = 0;
    if (n < 0) { perror("killall"); return 1; }
    char signom[32];
    if (sig2str(sig, signom)) snprintf(signom, sizeof signom, "%d", sig);
    int k = i;
    do {
        const char *nom = k < ac ? av[k] : NULL;     /* sans nom : tous ceux de l'utilisateur */
        int trouves = 0;
        for (int j = 0; j < n; j++) {
            /* le noyau garde 31 caracteres du nom */
            if (nom && strncmp(liste[j].nom, nom, sizeof liste[j].nom - 1)) continue;
            if (uid >= 0 && liste[j].uid != uid) continue;
            trouves++;
            if (essai || montre) printf("kill -%s %d\n", signom, liste[j].pid);
            if (essai) continue;
            fflush(stdout);
            if (kill(liste[j].pid, sig)) { perror(liste[j].nom); code = 1; }
        }
        if (!trouves) {
            if (!muet) dprintf(2, "killall: aucun processus %s\n", nom ? nom : "de cet utilisateur");
            code = 1;
        }
    } while (++k < ac);
    return code;
}
