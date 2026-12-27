/* sans nom : les paquets installes ; avec un nom : ses elements */
#include "paquet.h"

int liste(const char *racine, const char *nom)
{
    char c[512], rel[128], l[256];
    if (nom) {
        if (!nom_sur(nom)) return echec(nom, "nom refuse");
        snprintf(rel, sizeof rel, BASE "/%s", nom);
        FILE *f = joint(c, sizeof c, racine, rel) ? NULL : fopen(c, "r");
        if (!f) return echec(nom, "non installe");
        while (fgets(l, sizeof l, f)) if (strlen(l) > 2) printf("%s", l + 2);
        fclose(f);
        return 0;
    }
    DIR *d = joint(c, sizeof c, racine, BASE) ? NULL : opendir(c);
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d))) if (nom_sur(e->d_name)) printf("%s\n", e->d_name);
    closedir(d);
    return 0;
}
