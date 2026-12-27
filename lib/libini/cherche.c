/* un seul reglage */
#include <ini.h>
#include <string.h>

struct demande { const char *section, *cle; char *valeur; size_t taille; int vu; };

static int compare(const char *section, const char *cle, const char *valeur, void *avec)
{
    struct demande *d = avec;
    if (!strcmp(section, d->section) && !strcmp(cle, d->cle)) {
        snprintf(d->valeur, d->taille, "%s", valeur);
        d->vu = 1;
    }
    return 0;
}

int ini_cherche(const char *chemin, const char *section, const char *cle, char *valeur, size_t taille)
{
    struct demande d = { section, cle, valeur, taille, 0 };
    FILE *f = fopen(chemin, "r");
    if (!f) return -1;
    int r = ini_lit(f, compare, &d);
    fclose(f);
    return r ? -1 : !d.vu;
}
