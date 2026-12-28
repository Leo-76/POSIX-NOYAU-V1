/* whoami : nom de l'utilisateur effectif */
#include "libc.h"

int main(int ac, char **av)
{
    if (ac > 1) { dprintf(2, "usage: whoami\n"); return 1; }
    struct passwd *p = getpwuid(geteuid());
    if (!p) { dprintf(2, "whoami: utilisateur %u inconnu\n", (unsigned)geteuid()); return 1; }
    puts(p->pw_name);
    return 0;
}
