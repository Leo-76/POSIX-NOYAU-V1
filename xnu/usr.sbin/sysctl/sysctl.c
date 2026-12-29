/* sysctl [-n] -a | nom[=valeur]... : les valeurs que tient le noyau */
#include "libc.h"

static int nu;
static void montre(const struct sysctl_val *v) { nu ? puts(v->val) : printf("%s: %s\n", v->nom, v->val); }

int main(int ac, char **av)
{
    int i = 1, tout = 0, erreur = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++)
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'a') tout = 1;
            else if (*p == 'n') nu = 1;
            else goto usage;
        }
    if (tout ? i < ac : i == ac) goto usage;
    struct sysctl_val v;
    for (long k = 0; tout && !syscall(SYS_sysctl, (long)&v, k, 0); k++) montre(&v);
    for (long k = 0; tout && !syscall(SYS_mib, (long)&v, k, 0); k++) montre(&v);
    for (; i < ac; i++) {
        char *neuf = strchr(av[i], '=');
        if (neuf) *neuf++ = 0;
        memset(&v, 0, sizeof v);
        snprintf(v.nom, sizeof v.nom, "%s", av[i]);
        long r = strlen(av[i]) >= sizeof v.nom ? -1 : syscall(SYS_sysctl, (long)&v, -1L, (long)neuf);
        if (r < 0 && strlen(av[i]) < sizeof v.nom && errno == ENOENT) {
            r = syscall(SYS_mib, (long)&v, -1L, 0);        /* les noms de sys/xnu/bsd */
            if (r >= 0 && neuf) r = -1, errno = EPERM;
        }
        if (r < 0) {
            if (strlen(av[i]) >= sizeof v.nom || errno == ENOENT) dprintf(2, "sysctl: %s: nom inconnu\n", av[i]);
            else dprintf(2, "sysctl: %s: %s\n", av[i], strerror(errno));
            erreur = 1;
        } else montre(&v);
    }
    return fflush(stdout) ? 1 : erreur;
usage:
    dprintf(2, "usage: sysctl [-n] -a | nom[=valeur]...\n");
    return 1;
}
