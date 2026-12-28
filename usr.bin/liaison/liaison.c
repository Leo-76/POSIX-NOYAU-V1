/* cu, uucp, uucpd et learn : un seul programme, choisi par son nom */
#include "liaison.h"

int tout_ecrire(int fd, const void *t, size_t n)
{
    const char *p = t;
    while (n) {
        ssize_t k = write(fd, p, n);
        if (k <= 0) return -1;
        p += k; n -= k;
    }
    return 0;
}
int main(int ac, char **av)
{
    static const struct { const char *nom; int (*f)(int, char **); } t[] = {
        { "cu", cmd_cu }, { "uucp", cmd_uucp }, { "uucpd", cmd_uucpd }, { "learn", cmd_learn } };
    const char *nom = strrchr(av[0], '/');
    nom = nom ? nom + 1 : av[0];
    if (!strcmp(nom, "liaison") && ac > 1) nom = *++av, ac--;
    for (size_t i = 0; i < sizeof t / sizeof *t; i++)
        if (!strcmp(nom, t[i].nom)) return t[i].f(ac, av);
    dprintf(2, "usage: liaison cu|uucp|uucpd|learn [argument ...]\n");
    return 2;
}
