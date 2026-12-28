/* hostname [-s] : nom de la machine */
#include "libc.h"

int main(int ac, char **av)
{
    int court = ac == 2 && !strcmp(av[1], "-s");
    if (ac > 1 && !court) {
        dprintf(2, av[1][0] == '-' ? "usage: hostname [-s]\n" : "hostname: le noyau ne permet pas de changer le nom\n");
        return 1;
    }
    struct utsname u;
    if (uname(&u)) { perror("hostname"); return 1; }
    if (court) u.nodename[strcspn(u.nodename, ".")] = 0;
    puts(u.nodename);
    return 0;
}
