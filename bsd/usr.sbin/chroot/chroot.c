/* chroot [-u utilisateur] [-g groupe] dossier [commande [argument...]] : lance la commande avec
   dossier pour racine (root). Sans commande : /bin/sh, cherche dans la nouvelle racine. */
#include "libc.h"

static int echec(const char *s) { dprintf(2, "chroot: %s : %s\n", s, strerror(errno)); return 1; }

int main(int ac, char **av)
{
    const char *u = NULL, *g = NULL;
    int c;
    while ((c = getopt(ac, av, "+u:g:")) != -1) {
        if (c == 'u') u = optarg;
        else if (c == 'g') g = optarg;
        else goto usage;
    }
    if (optind >= ac) goto usage;
    /* les noms sont cherches avant de changer de racine */
    long uid = -1, gid = -1;
    char *f;
    if (u) {
        struct passwd *p = getpwnam(u);
        if (p) uid = p->pw_uid, gid = p->pw_gid;
        else if ((uid = strtol(u, &f, 10)), !isdigit((unsigned char)*u) || *f) { dprintf(2, "chroot: utilisateur inconnu : %s\n", u); return 1; }
    }
    if (g) {
        struct group *p = getgrnam(g);
        if (p) gid = p->gr_gid;
        else if ((gid = strtol(g, &f, 10)), !isdigit((unsigned char)*g) || *f) { dprintf(2, "chroot: groupe inconnu : %s\n", g); return 1; }
    }
    if (chroot(av[optind]) || chdir("/")) return echec(av[optind]);
    if ((gid >= 0 || uid >= 0) && setgroups(0, NULL)) return echec("setgroups");
    if (gid >= 0 && setgid(gid)) return echec("setgid");
    if (uid >= 0 && setuid(uid)) return echec("setuid");
    if (optind + 1 < ac) {
        execvp(av[optind + 1], av + optind + 1);
        echec(av[optind + 1]);
    } else {
        execv("/bin/sh", (char *[]){ "sh", NULL });
        echec("/bin/sh");
    }
    return errno == ENOENT ? 127 : 126;
usage:
    dprintf(2, "usage: chroot [-u utilisateur] [-g groupe] dossier [commande [argument...]]\n");
    return 1;
}
