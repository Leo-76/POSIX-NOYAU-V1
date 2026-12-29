/* periodic daily|weekly|monthly|dossier : execute, par ordre de nom, les scripts executables de
   /etc/periodic/<periode> (ou du dossier donne par son chemin). Chaque script lit /etc/rc.conf pour
   savoir s'il a quelque chose a faire. Code 1 si l'un d'eux echoue. */
#include <libc.h>
#include <sys/wait.h>

static int compare(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

int main(int ac, char **av)
{
    if (ac != 2) { dprintf(2, "usage: periodic daily|weekly|monthly|/dossier\n"); return 2; }
    char dossier[PATH_MAX], *noms[64];
    if (*av[1] == '/') strlcpy(dossier, av[1], sizeof dossier);
    else snprintf(dossier, sizeof dossier, "/etc/periodic/%s", av[1]);
    DIR *d = opendir(dossier);
    if (!d) { perror(dossier); return 1; }
    struct dirent *e;
    int n = 0, rendu = 0;
    while ((e = readdir(d)) && n < 64) if (e->d_name[0] != '.') noms[n++] = strdup(e->d_name);
    closedir(d);
    qsort(noms, n, sizeof *noms, compare);
    for (int i = 0; i < n; i++) {
        char p[PATH_MAX];
        struct stat s;
        snprintf(p, sizeof p, "%s/%s", dossier, noms[i]);
        if (stat(p, &s) || !S_ISREG(s.st_mode) || !(s.st_mode & 0111)) continue;
        /* root n'execute pas un script que d'autres peuvent reecrire */
        if (!geteuid() && (s.st_uid || (s.st_mode & 022))) { dprintf(2, "periodic: %s ignore (droits)\n", p); rendu = 1; continue; }
        fflush(stdout);
        pid_t f = fork();
        if (!f) { execl(p, p, (char *)NULL); perror(p); _exit(127); }
        int etat = 0;
        if (f < 0 || waitpid(f, &etat, 0) < 0 || etat) rendu = 1;
    }
    return rendu;
}
