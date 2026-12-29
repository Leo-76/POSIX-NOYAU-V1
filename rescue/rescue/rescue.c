/* rescue : le nom sous lequel il est appele choisit le programme (sh, les commandes de disques,
   sinon les utilitaires de boite). Les programmes viennent de bin/ et sbin/, voir le Makefile. */
#include <libc.h>

int main_sh(int, char **), main_boite(int, char **), main_disques(int, char **);

int main(int ac, char **av)
{
    static const char disques[] = " disques mkfs mount umount mknod icheck dcheck ncheck clri dump restor ";
    const char *c = strrchr(av[0], '/'); c = c ? c + 1 : av[0];
    if (!strcmp(c, "rescue")) {
        if (ac < 2) { dprintf(2, "usage: rescue commande [argument...]\n"); return 2; }
        c = *++av; ac--;
    }
    if (!strcmp(c, "sh")) return main_sh(ac, av);
    char mot[64];
    snprintf(mot, sizeof mot, " %s ", c);
    if (strstr(disques, mot)) return main_disques(ac, av);
    return main_boite(ac, av);
}
