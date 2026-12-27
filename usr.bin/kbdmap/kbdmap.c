/* kbdmap -l | nom | -c nom : liste, affiche ou charge (root) les dispositions de clavier */
#include <libc.h>
#include "kbdmap.h"

static void touche(unsigned char c)
{
    if (!c) printf("   -  ");
    else if (c > 32 && c < 127) printf("   %c  ", c);
    else printf("  #%-3d", c);
}

static int liste(void)
{
    DIR *d = opendir(DOSSIER);
    if (!d) { perror(DOSSIER); return 2; }
    for (struct dirent *e; (e = readdir(d));) {
        char *point = strstr(e->d_name, ".kbd");
        if (point && !point[4]) { *point = 0; puts(e->d_name); }
    }
    closedir(d);
    return 0;
}

static int installe(const struct disposition *d)
{
    int fd = open("/dev/clavier", O_WRONLY);
    if (fd < 0 || write(fd, d, sizeof *d) != (ssize_t)sizeof *d) { perror("kbdmap: /dev/clavier"); return 1; }
    return close(fd) ? 1 : 0;
}

int main(int ac, char **av)
{
    static struct disposition d;
    if (ac == 3 && !strcmp(av[1], "-c")) return charge(av[2], &d, 0) ? 1 : installe(&d);
    if (ac != 2 || !strcmp(av[1], "-c")) { dprintf(2, "usage: kbdmap -l | kbdmap nom | kbdmap -c nom\n"); return 2; }
    if (!strcmp(av[1], "-l")) return liste();
    if (charge(av[1], &d, 0)) return 1;
    puts("code  normal maj  altgr");
    for (int c = 1; c < NTOUCHES; c++) {
        if (d.normal[c] <= 32 && !d.majuscule[c]) continue;
        printf("%-4d", c);
        touche(d.normal[c]); touche(d.majuscule[c]); touche(d.altgr[c]);
        putchar('\n');
    }
    return 0;
}
