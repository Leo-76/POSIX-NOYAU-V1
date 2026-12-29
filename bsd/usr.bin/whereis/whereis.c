/* whereis [-bm] nom... : ou sont le programme et la page de manuel */
#include "libc.h"

static const char *const programmes[] = { "/bin", "/sbin", "/usr/bin", "/usr/sbin" };

static int montre(const char *chemin)
{
    struct stat s;
    if (stat(chemin, &s) || !S_ISREG(s.st_mode)) return 0;
    printf(" %s", chemin);
    return 1;
}
int main(int ac, char **av)
{
    int bin = 0, man = 0, c, code = 0;
    while ((c = getopt(ac, av, "bm")) != -1) {
        if (c == 'b') bin = 1;
        else if (c == 'm') man = 1;
        else goto usage;
    }
    if (optind == ac) goto usage;
    if (!bin && !man) bin = man = 1;
    for (int i = optind; i < ac; i++) {
        char chemin[256];
        int trouve = 0;
        printf("%s:", av[i]);
        if (strchr(av[i], '/')) { putchar('\n'); code = 1; continue; }
        for (int k = 0; bin && k < 4; k++) {
            snprintf(chemin, sizeof chemin, "%s/%s", programmes[k], av[i]);
            trouve |= montre(chemin);
        }
        if (man) {
            snprintf(chemin, sizeof chemin, "/usr/share/man/man1/%s.1", av[i]);
            trouve |= montre(chemin);
        }
        putchar('\n');
        if (!trouve) code = 1;
    }
    return code;
usage:
    dprintf(2, "usage: whereis [-bm] nom...\n");
    return 1;
}
