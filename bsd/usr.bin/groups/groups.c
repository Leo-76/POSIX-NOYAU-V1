/* groups [utilisateur] : noms des groupes */
#include "libc.h"

static gid_t deja[64];
static int n;

static void ecrit(gid_t g)
{
    for (int i = 0; i < n; i++) if (deja[i] == g) return;
    if (n == 64) return;
    struct group *gr = getgrgid(g);
    if (n) putchar(' ');
    if (gr) fputs(gr->gr_name, stdout); else printf("%u", (unsigned)g);
    deja[n++] = g;
}

int main(int ac, char **av)
{
    if (ac > 2) { dprintf(2, "usage: groups [utilisateur]\n"); return 1; }
    if (ac == 2) {
        struct passwd *p = getpwnam(av[1]);
        if (!p) { dprintf(2, "groups: utilisateur inconnu : %s\n", av[1]); return 1; }
        gid_t principal = p->pw_gid, autres[64];
        int na = 0;
        setgrent();
        for (struct group *g; (g = getgrent()); )
            for (char **m = g->gr_mem; *m; m++) if (!strcmp(*m, av[1]) && na < 64) autres[na++] = g->gr_gid;
        endgrent();
        ecrit(principal);
        for (int i = 0; i < na; i++) ecrit(autres[i]);
    } else {
        gid_t sup[64];
        int ns = getgroups(64, sup);
        ecrit(getegid());
        for (int i = 0; i < ns; i++) ecrit(sup[i]);
    }
    putchar('\n');
    return fflush(stdout) ? 1 : 0;
}
