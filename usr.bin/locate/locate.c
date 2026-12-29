/* locate motif... : les noms de la base qui contiennent le motif, ou y repondent s'il a * ? [.
   locate -u [dossier] : reconstruit /var/db/locate.base (root). La base ne liste que ce que tout le
   monde peut lire : les dossiers fermes a « others » n'y sont pas descendus. */
#include <libc.h>
#include <fnmatch.h>

#define BASE "/var/db/locate.base"

static void parcourt(FILE *f, const char *dossier)
{
    DIR *d = opendir(dossier);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        char p[PATH_MAX];
        struct stat s;
        if (snprintf(p, sizeof p, "%s/%s", strcmp(dossier, "/") ? dossier : "", e->d_name) >= (int)sizeof p) continue;
        if (lstat(p, &s)) continue;
        fprintf(f, "%s\n", p);
        if (S_ISDIR(s.st_mode) && (s.st_mode & 5) == 5) parcourt(f, p);
    }
    closedir(d);
}

int main(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: locate motif... | locate -u [dossier]\n"); return 2; }
    if (!strcmp(av[1], "-u")) {
        if (mkdir("/var/db", 0755) && errno != EEXIST) { perror("/var/db"); return 1; }
        FILE *f = fopen(BASE ".neuf", "w");
        if (!f) { perror(BASE ".neuf"); return 1; }
        parcourt(f, ac > 2 ? av[2] : "/");
        if (fclose(f) || chmod(BASE ".neuf", 0644) || rename(BASE ".neuf", BASE)) { perror(BASE); return 1; }
        return 0;
    }
    FILE *f = fopen(BASE, "r");
    if (!f) { dprintf(2, "locate: pas de base : lancer « locate -u » (root)\n"); return 1; }
    char *l = NULL;
    size_t c = 0;
    int trouve = 0;
    while (getline(&l, &c, f) > 0) {
        l[strcspn(l, "\n")] = 0;
        for (int i = 1; i < ac; i++)
            if (strpbrk(av[i], "*?[") ? !fnmatch(av[i], l, 0) : strstr(l, av[i]) != NULL) { puts(l); trouve = 1; break; }
    }
    return fflush(stdout) ? 1 : !trouve;
}
