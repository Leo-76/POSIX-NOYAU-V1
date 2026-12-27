/* fabrique un paquet a partir d'un dossier (fichiers ordinaires et dossiers seulement) */
#include "paquet.h"

static int ajoute(int fd, const char *base, const char *rel)
{
    char plein[512];
    if (joint(plein, sizeof plein, base, rel)) return echec(rel, "chemin trop long");
    struct stat s;
    if (lstat(plein, &s)) return echec(plein, strerror(errno));
    if (S_ISREG(s.st_mode)) {
        int f = open(plein, O_RDONLY);
        if (f < 0) return echec(plein, strerror(errno));
        dprintf(fd, "f %o %ld %s\n", (unsigned)(s.st_mode & 0755), (long)s.st_size, rel);
        char b[4096]; long reste = s.st_size; ssize_t n = 0;
        while (reste > 0 && (n = read(f, b, reste < (long)sizeof b ? (size_t)reste : sizeof b)) > 0) {
            if (write(fd, b, n) != n) break;
            reste -= n;
        }
        close(f);
        return reste ? echec(plein, "copie incomplete") : 0;
    }
    if (!S_ISDIR(s.st_mode)) return echec(plein, "ni fichier ni dossier");
    dprintf(fd, "d %o 0 %s\n", (unsigned)(s.st_mode & 0755), rel);
    DIR *d = opendir(plein);
    if (!d) return echec(plein, strerror(errno));
    int r = 0; struct dirent *e;
    while (!r && (e = readdir(d))) {
        char sous[256];
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        r = joint(sous, sizeof sous, rel, e->d_name) ? echec(e->d_name, "chemin trop long") : ajoute(fd, base, sous);
    }
    closedir(d);
    return r;
}
int cree(const char *nom, const char *dossier, const char *archive)
{
    if (!nom_sur(nom)) return echec(nom, "nom refuse");
    DIR *d = opendir(dossier);
    if (!d) return echec(dossier, strerror(errno));
    int fd = open(archive, O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd < 0) { closedir(d); return echec(archive, strerror(errno)); }
    dprintf(fd, "PQT1 %s\n", nom);
    int r = 0; struct dirent *e;
    while (!r && (e = readdir(d)))
        if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) r = ajoute(fd, dossier, e->d_name);
    closedir(d);
    close(fd);
    if (r) unlink(archive);
    return r;
}
