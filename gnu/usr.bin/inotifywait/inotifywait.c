/* inotifywait [-m] fichier... : attend un changement et l'ecrit */
#include "libc.h"
#include <sys/inotify.h>

int main(int ac, char **av)
{
    int i = 1, sans_fin = 0;
    if (i < ac && !strcmp(av[i], "-m")) sans_fin = 1, i++;
    if (i >= ac || av[i][0] == '-' || ac - i > 16) { fprintf(stderr, "usage: inotifywait [-m] fichier...\n"); return 1; }
    int fd = inotify_init(), premier = i, wd[16];
    if (fd < 0) { perror("inotifywait"); return 1; }
    for (; i < ac; i++)
        if ((wd[i - premier] = inotify_add_watch(fd, av[i], IN_ALL_EVENTS)) < 0) { perror(av[i]); return 1; }
    for (;;) {
        static unsigned long t[512];
        ssize_t n = read(fd, t, sizeof t);
        if (n <= 0) { perror("inotifywait"); return 1; }
        for (char *p = (char *)t; p < (char *)t + n; ) {
            struct inotify_event *e = (struct inotify_event *)p;
            p += sizeof *e + e->len;
            if (e->mask & IN_IGNORED) continue;
            const char *chemin = "?";
            for (int k = 0; k < ac - premier; k++) if (wd[k] == e->wd) chemin = av[premier + k];
            printf("%s %s%s%s %s\n", chemin,
                   e->mask & IN_CREATE ? "CREATE" : e->mask & IN_DELETE ? "DELETE" : e->mask & IN_MODIFY ? "MODIFY" :
                   e->mask & IN_DELETE_SELF ? "DELETE_SELF" : "Q_OVERFLOW",
                   e->mask & IN_ISDIR ? ",ISDIR" : "", "", e->len ? e->name : "");
            fflush(stdout);
            if (!sans_fin) return 0;
        }
    }
}
