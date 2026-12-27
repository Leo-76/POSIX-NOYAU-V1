/* retire les fichiers d'un paquet, puis ses dossiers s'ils sont vides */
#include "paquet.h"

#define MAX 512
int retire(const char *racine, const char *nom)
{
    char base[512], plein[512], rel[128], l[256];
    if (!nom_sur(nom)) return echec(nom, "nom refuse");
    snprintf(rel, sizeof rel, BASE "/%s", nom);
    FILE *f = !parents_surs(racine, rel) || joint(base, sizeof base, racine, rel) ? NULL : fopen(base, "r");
    if (!f) return echec(nom, "non installe");
    static char *e[MAX]; int n = 0, r = 0;
    while (n < MAX && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; e[n++] = strdup(l); }
    fclose(f);
    while (n--) {                               /* a l'envers : le contenu avant le dossier */
        const char *p = e[n] && strlen(e[n]) > 2 ? e[n] + 2 : "";
        if (!chemin_sur(p) || !parents_surs(racine, p) || joint(plein, sizeof plein, racine, p)) { r = echec(p, "chemin refuse"); continue; }
        if (e[n][0] == 'd') rmdir(plein);
        else if (unlink(plein) && errno != ENOENT) r = echec(p, strerror(errno));
    }
    if (!r && unlink(base)) r = echec(nom, strerror(errno));
    return r;
}
