/* service -l | nom action : les services sont les scripts de /etc/rc.d, lances avec un
   environnement neuf. Actions usuelles : start, stop, restart, status. */
#include "libc.h"

#define SCRIPTS "/etc/rc.d"

static int compare(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

static int liste(void)
{
    DIR *d = opendir(SCRIPTS);
    if (!d) { perror(SCRIPTS); return 1; }
    static char *noms[64];
    int n = 0;
    struct dirent *e;
    while (n < 64 && (e = readdir(d))) if (e->d_name[0] != '.') noms[n++] = strdup(e->d_name);
    closedir(d);
    qsort(noms, n, sizeof *noms, compare);
    for (int i = 0; i < n; i++) puts(noms[i]);
    return 0;
}

int main(int ac, char **av)
{
    if (ac == 2 && !strcmp(av[1], "-l")) return liste();
    if (ac < 3 || av[1][0] == '-' || av[1][0] == '.' || strchr(av[1], '/')) {
        dprintf(2, "usage: service -l | nom start|stop|restart|status\n");
        return 1;
    }
    char chemin[PATH_MAX];
    snprintf(chemin, sizeof chemin, SCRIPTS "/%s", av[1]);
    if (access(chemin, X_OK)) { dprintf(2, "service: %s : %s\n", av[1], errno == ENOENT ? "service inconnu" : strerror(errno)); return 1; }
    char *env[] = { "PATH=/bin", "HOME=/", "TERM=vt100", NULL };
    if (chdir("/")) return 1;
    av[1] = chemin;
    execve(chemin, av + 1, env);
    perror(chemin);
    return 126;
}
