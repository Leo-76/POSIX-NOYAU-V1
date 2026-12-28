/* truncate [-c] -s [+|-]taille[K|M|G] fichier... : fixe la longueur d'un fichier */
#include "libc.h"

static int usage(void) { dprintf(2, "usage: truncate [-c] -s [+|-]taille[K|M|G] fichier...\n"); return 1; }

int main(int ac, char **av)
{
    int i = 1, sans_creer = 0, erreur = 0;
    const char *t = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-c")) sans_creer = 1;
        else if (!strcmp(av[i], "-s") && i + 1 < ac) t = av[++i];
        else return usage();
    }
    if (!t || i >= ac) return usage();
    int sens = *t == '+' ? 1 : *t == '-' ? -1 : 0;
    char *f;
    if (sens) t++;
    if (!isdigit((unsigned char)*t)) return usage();
    long n = strtol(t, &f, 10), unite = 1;
    if (*f == 'K') unite = 1024, f++;
    else if (*f == 'M') unite = 1048576, f++;
    else if (*f == 'G') unite = 1073741824, f++;
    if (*f || n > (1L << 40) / unite) return usage();
    n *= unite;
    for (; i < ac; i++) {
        int fd = open(av[i], O_WRONLY | (sans_creer ? 0 : O_CREAT), 0666);
        if (fd < 0) { if (!(sans_creer && errno == ENOENT)) { perror(av[i]); erreur = 1; } continue; }
        struct stat s;
        long l = n;
        if (fstat(fd, &s)) { perror(av[i]); erreur = 1; close(fd); continue; }
        if (sens) l = s.st_size + sens * n;
        if (ftruncate(fd, l < 0 ? 0 : l)) { perror(av[i]); erreur = 1; }
        close(fd);
    }
    return erreur;
}
