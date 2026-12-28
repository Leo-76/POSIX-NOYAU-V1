/* hostname [-s] | nom : donne le nom de la machine, ou le change (root) */
#include "libc.h"

int main(int ac, char **av)
{
    int court = ac == 2 && !strcmp(av[1], "-s");
    if (ac > 2 || (ac == 2 && !court && av[1][0] == '-')) { dprintf(2, "usage: hostname [-s] | nom\n"); return 1; }
    if (ac == 2 && !court) {
        struct sysctl_val v = { .nom = "kern.hostname" };
        if (syscall(SYS_sysctl, (long)&v, -1L, (long)av[1]) < 0) { perror("hostname"); return 1; }
        return 0;
    }
    struct utsname u;
    if (uname(&u)) { perror("hostname"); return 1; }
    if (court) u.nodename[strcspn(u.nodename, ".")] = 0;
    puts(u.nodename);
    return 0;
}
