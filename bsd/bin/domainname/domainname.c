/* domainname [nom] : affiche le nom de domaine NIS, ou le pose (root) ; "" l'efface */
#include "libc.h"

int main(int ac, char **av)
{
    if (ac > 2 || (ac == 2 && av[1][0] == '-')) { dprintf(2, "usage: domainname [nom]\n"); return 1; }
    struct sysctl_val v = { .nom = "kern.domainname" };
    if (syscall(SYS_sysctl, (long)&v, -1L, ac == 2 ? (long)av[1] : 0L) < 0) { perror("domainname"); return 1; }
    if (ac == 1) puts(v.val);
    return 0;
}
