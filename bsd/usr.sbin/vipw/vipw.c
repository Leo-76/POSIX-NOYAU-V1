/* vipw [-e editeur] : modifie /etc/passwd sous verrou (root). L'editeur ($EDITOR, sinon vi)
   travaille sur une copie, installee seulement si chaque ligne est correcte. */
#include "../comptes.h"

static int numero(const char *s)
{
    if (!*s || strlen(s) > 9) return 0;
    while (*s) if (!isdigit((unsigned char)*s++)) return 0;
    return 1;
}

/* rend 0 si la copie est un fichier de comptes acceptable */
static int verifie(const char *chemin)
{
    FILE *f = fopen(chemin, "r");
    if (!f) return 1;
    char l[512];
    int n = 0, faux = 0, racine = 0;
    while (fgets(l, sizeof l, f)) {
        n++;
        size_t k = strlen(l);
        if (!k || l[k - 1] != '\n') { dprintf(2, "vipw: ligne %d trop longue ou sans fin de ligne\n", n); faux = 1; break; }
        l[k - 1] = 0;
        char *champ[8], *p = l;
        int m = 0;
        while (m < 8 && (champ[m] = strsep(&p, ":"))) m++;
        if (m != 7 || !*champ[0] || !numero(champ[2]) || !numero(champ[3]) || *champ[5] != '/') {
            dprintf(2, "vipw: ligne %d incorrecte (nom:x:uid:gid:commentaire:dossier:shell)\n", n);
            faux = 1;
        } else if (!strcmp(champ[0], "root") && atoi(champ[2]) == 0) racine = 1;
    }
    fclose(f);
    if (!racine) { dprintf(2, "vipw: le compte root (numero 0) doit rester\n"); faux = 1; }
    return faux;
}

int main(int ac, char **av)
{
    const char *editeur = getenv("EDITOR");
    if (ac == 3 && !strcmp(av[1], "-e")) editeur = av[2];
    else if (ac != 1) { dprintf(2, "usage: vipw [-e editeur]\n"); return 1; }
    if (!editeur || !*editeur) editeur = "vi";
    if (geteuid()) { dprintf(2, "vipw: reserve a root\n"); return 1; }
    int fd = verrouille("vipw"), rendu = 1;
    if (fd < 0) return 1;
    if (recopie("/etc/passwd", fd) || close(fd)) { perror("vipw"); goto fin; }
    signal(SIGINT, SIG_IGN); signal(SIGQUIT, SIG_IGN);
    pid_t fils = fork();
    if (!fils) {
        signal(SIGINT, SIG_DFL); signal(SIGQUIT, SIG_DFL);
        execlp(editeur, editeur, VERROU, (char *)0);
        perror(editeur);
        _exit(127);
    }
    int e = 1;
    while (fils > 0 && waitpid(fils, &e, 0) < 0 && errno == EINTR) { }
    if (e) { dprintf(2, "vipw: l'editeur a echoue, rien n'est change\n"); goto fin; }
    if (verifie(VERROU)) { dprintf(2, "vipw: rien n'est change\n"); goto fin; }
    if (chmod(VERROU, 0644) || rename(VERROU, "/etc/passwd")) { perror("vipw"); goto fin; }
    return 0;
fin:
    unlink(VERROU);
    return rendu;
}
