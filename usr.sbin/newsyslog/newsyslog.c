/* newsyslog [-nvF] [-f config] : fait tourner les journaux trop gros. Une ligne de
   /etc/newsyslog.conf : fichier nombre taille_Ko. Le journal est copie en fichier.0 (les anciens
   glissent en .1, .2...) puis vide sur place : qui le tient ouvert continue d'y ecrire. -F force,
   -n montre sans rien faire. Pas de compression. */
#include <libc.h>

static int simule, bavard, force;

static int copie(const char *de, const char *vers, mode_t mode)
{
    char t[4096];
    int e = open(de, O_RDONLY), s = e < 0 ? -1 : open(vers, O_WRONLY | O_CREAT | O_TRUNC, mode);
    ssize_t n = -1;
    if (s >= 0) while ((n = read(e, t, sizeof t)) > 0) if (write(s, t, n) != n) { n = -1; break; }
    if (e >= 0) close(e);
    if (s >= 0 && close(s)) n = -1;
    return n ? -1 : 0;
}

static int tourne(const char *f, int nombre, long ko)
{
    struct stat s;
    if (lstat(f, &s)) return 0;                 /* pas encore de journal */
    if (!S_ISREG(s.st_mode)) { dprintf(2, "newsyslog: %s : pas un fichier ordinaire\n", f); return 1; }
    if (!force && s.st_size < ko * 1024) return 0;
    if (bavard || simule) printf("newsyslog: %s (%ld octets) tourne\n", f, (long)s.st_size);
    if (simule) return 0;
    char a[PATH_MAX], b[PATH_MAX];
    for (int i = nombre - 1; i > 0; i--) {
        snprintf(a, sizeof a, "%s.%d", f, i - 1);
        snprintf(b, sizeof b, "%s.%d", f, i);
        if (rename(a, b) && errno != ENOENT) { perror(a); return 1; }
    }
    snprintf(a, sizeof a, "%s.0", f);
    if ((nombre > 0 && copie(f, a, s.st_mode & 0777)) || truncate(f, 0)) { perror(f); return 1; }
    return 0;
}

int main(int ac, char **av)
{
    const char *config = "/etc/newsyslog.conf";
    int c, rendu = 0;
    while ((c = getopt(ac, av, "nvFf:")) != -1) {
        if (c == 'n') simule = 1;
        else if (c == 'v') bavard = 1;
        else if (c == 'F') force = 1;
        else if (c == 'f') config = optarg;
        else { dprintf(2, "usage: newsyslog [-nvF] [-f config]\n"); return 2; }
    }
    FILE *f = fopen(config, "r");
    if (!f) { perror(config); return 1; }
    char l[512];
    while (fgets(l, sizeof l, f)) {
        char *nom = strtok(l, " \t\n"), *nb, *ko;
        if (!nom || *nom == '#') continue;
        nb = strtok(NULL, " \t\n");
        ko = strtok(NULL, " \t\n");
        if (!ko || *nom != '/' || atoi(nb) < 0 || atoi(nb) > 99) { dprintf(2, "newsyslog: ligne refusee : %s\n", nom); rendu = 1; continue; }
        rendu |= tourne(nom, atoi(nb), atol(ko));
    }
    fclose(f);
    return rendu;
}
