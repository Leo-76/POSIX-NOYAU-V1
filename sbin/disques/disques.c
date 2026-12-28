/* un seul programme, choisi par le nom sous lequel il est lance */
#include "disques.h"

int main(int ac, char **av)
{
    static const struct { const char *nom; int (*f)(int, char **); } c[] = {
#define C(n) { #n, cmd_##n }
        C(mkfs), C(mount), C(umount), C(mknod), C(icheck), C(dcheck), C(ncheck), C(clri), C(dump), C(restor) };
    const char *nom = strrchr(av[0], '/');
    nom = nom ? nom + 1 : av[0];
    if (!strcmp(nom, "disques") && ac > 1) nom = av[1], av++, ac--;
    for (size_t i = 0; i < sizeof c / sizeof *c; i++) if (!strcmp(nom, c[i].nom)) return c[i].f(ac, av);
    dprintf(2, "usage: disques commande [argument ...]\n");
    return 2;
}
