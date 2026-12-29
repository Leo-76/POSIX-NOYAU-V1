/* getfattr [-d] [-n nom] fichier... : attributs etendus « user. » */
#include "libc.h"
#include <sys/xattr.h>

static int montre(const char *f, const char *nom, int valeur)
{
    char v[XATTR_SIZE_MAX + 1];
    if (!valeur) { printf("%s\n", nom); return 0; }
    ssize_t n = getxattr(f, nom, v, XATTR_SIZE_MAX);
    if (n < 0) { fprintf(stderr, "getfattr: %s: %s: %s\n", f, nom, strerror(errno)); return 1; }
    v[n] = 0;
    printf("%s=\"%s\"\n", nom, v);
    return 0;
}

int main(int ac, char **av)
{
    int i = 1, valeurs = 0, erreur = 0;
    const char *un = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-d")) valeurs = 1;
        else if (!strcmp(av[i], "-n") && i + 1 < ac) un = av[++i], valeurs = 1;
        else break;
    }
    if (i >= ac || av[i][0] == '-') { fprintf(stderr, "usage: getfattr [-d] [-n nom] fichier...\n"); return 1; }
    for (; i < ac; i++) {
        static char liste[4096];
        ssize_t n = un ? 0 : listxattr(av[i], liste, sizeof liste);
        if (n < 0) { perror(av[i]); erreur = 1; continue; }
        if (!un && !n) continue;
        printf("# file: %s\n", av[i]);
        if (un) erreur |= montre(av[i], un, 1);
        else for (char *p = liste; p < liste + n; p += strlen(p) + 1) erreur |= montre(av[i], p, valeurs);
    }
    return erreur;
}
