/* installe : tout le paquet est verifie avant la premiere ecriture ; rien n'est ecrase */
#include "paquet.h"

static int ligne(FILE *f, char *l, int max)
{
    if (!fgets(l, max, f)) return 0;
    size_t n = strlen(l);
    if (!n || l[n - 1] != '\n') return -1;
    l[n - 1] = 0;
    return 1;
}
/* ecrire = 0 : verification seule ; liste recoit les elements crees */
static int parcourt(const char *racine, FILE *f, int ecrire, FILE *liste)
{
    char l[512], plein[512]; int k;
    while ((k = ligne(f, l, sizeof l)) > 0) {
        char genre = l[0], *p = l + 2; struct stat s;
        if ((genre != 'd' && genre != 'f') || l[1] != ' ') return echec("paquet", "abime");
        unsigned mode = strtoul(p, &p, 8) & 0755;
        if (*p++ != ' ') return echec("paquet", "abime");
        long taille = strtol(p, &p, 10);
        if (*p++ != ' ' || taille < 0 || taille > (2L << 20)) return echec("paquet", "abime");
        if (!chemin_sur(p) || !parents_surs(racine, p) || joint(plein, sizeof plein, racine, p)) return echec(p, "chemin refuse");
        if (!strncmp(p, BASE, strlen(BASE))) return echec(p, "chemin reserve");
        int existe = !lstat(plein, &s);
        if (existe && (genre == 'f' || !S_ISDIR(s.st_mode))) return echec(p, "existe deja");
        if (ecrire && genre == 'd' && !existe) {
            if (mkdir(plein, mode)) return echec(p, strerror(errno));
            fprintf(liste, "d %s\n", p);
        }
        int fd = -1;
        if (ecrire && genre == 'f') {
            if ((fd = open(plein, O_WRONLY | O_CREAT | O_EXCL, mode)) < 0) return echec(p, strerror(errno));
            fprintf(liste, "f %s\n", p);
        }
        if (genre == 'f') for (long reste = taille; reste > 0; ) {
            char b[4096]; size_t n = fread(b, 1, reste < (long)sizeof b ? (size_t)reste : sizeof b, f);
            if (!n || (fd >= 0 && write(fd, b, n) != (ssize_t)n)) { if (fd >= 0) close(fd); return echec(p, "donnees incompletes"); }
            reste -= n;
        }
        if (fd >= 0) close(fd);
    }
    return k ? echec("paquet", "abime") : 0;
}
static void prepare_base(const char *racine)
{
    static const char *d[] = { "var", "var/db", BASE };
    char c[512];
    for (int i = 0; i < 3; i++) if (!joint(c, sizeof c, racine, d[i])) mkdir(c, 0755);
}
int installe(const char *racine, const char *archive)
{
    FILE *f = fopen(archive, "r");
    if (!f) return echec(archive, strerror(errno));
    char l[512], nom[64], base[512], rel[128];
    if (ligne(f, l, sizeof l) != 1 || strncmp(l, "PQT1 ", 5) || !nom_sur(l + 5)) { fclose(f); return echec(archive, "ce n'est pas un paquet"); }
    snprintf(nom, sizeof nom, "%s", l + 5);
    snprintf(rel, sizeof rel, BASE "/%s", nom);
    struct stat s;
    if (!parents_surs(racine, rel) || joint(base, sizeof base, racine, rel)) { fclose(f); return echec(nom, "base refusee"); }
    if (!lstat(base, &s)) { fclose(f); return echec(nom, "deja installe"); }
    long debut = ftell(f);
    int r = parcourt(racine, f, 0, NULL);
    if (!r) {
        prepare_base(racine);
        FILE *liste = fopen(base, "w");
        if (!liste) r = echec(base, strerror(errno));
        else {
            fseek(f, debut, SEEK_SET);
            r = parcourt(racine, f, 1, liste);
            fclose(liste);
            if (r) dprintf(2, "paquet: installation partielle, a defaire avec : paquet retirer %s\n", nom);
        }
    }
    fclose(f);
    return r;
}
