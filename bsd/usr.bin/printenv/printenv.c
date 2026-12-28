/* printenv [nom...] : valeurs de l'environnement */
#include "libc.h"

int main(int ac, char **av)
{
    int r = 0;
    if (ac == 1) for (int i = 0; environ[i]; i++) puts(environ[i]);
    for (int i = 1; i < ac; i++) {
        const char *v = getenv(av[i]);
        if (v) puts(v); else r = 1;
    }
    return fflush(stdout) ? 2 : r;
}
