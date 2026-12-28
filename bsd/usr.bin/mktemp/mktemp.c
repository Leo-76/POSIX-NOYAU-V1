/* mktemp [-dqu] [modele] : cree un fichier temporaire au nom neuf et ecrit ce nom */
#include "libc.h"
#include <unistd.h>

int main(int ac, char **av)
{
    int i = 1, rep = 0, muet = 0, oter = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'd') rep = 1; else if (*o == 'q') muet = 1; else if (*o == 'u') oter = 1; else goto usage;
        }
    }
    if (ac - i > 1) goto usage;
    char nom[PATH_MAX];
    const char *base = getenv("TMPDIR");
    if (i < ac) snprintf(nom, sizeof nom, "%s", av[i]);
    else snprintf(nom, sizeof nom, "%s/tmp.XXXXXXXXXX", base && *base ? base : "/tmp");
    size_t l = strlen(nom), x = l;
    while (x && nom[x - 1] == 'X') x--;
    if (l - x < 6) { if (!muet) dprintf(2, "mktemp: le modele doit finir par au moins six X\n"); return 1; }
    for (size_t k = x; k < l - 6; k++) {                /* les X en plus des six derniers */
        unsigned char o;
        if (getentropy(&o, 1)) { perror("mktemp"); return 1; }
        nom[k] = "abcdefghijklmnopqrstuvwxyz0123456789"[o % 36];
    }
    if (rep ? !mkdtemp(nom) : 0) goto echec;
    if (!rep) { int f = mkstemp(nom); if (f < 0) goto echec; close(f); }
    if (oter && (rep ? rmdir(nom) : unlink(nom))) goto echec;
    puts(nom);
    return fflush(stdout) ? 1 : 0;
echec:
    if (!muet) perror("mktemp");
    return 1;
usage:
    dprintf(2, "usage: mktemp [-dqu] [modele]\n");
    return 1;
}
