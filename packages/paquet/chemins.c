/* aucun chemin d'un paquet ne doit sortir de la racine */
#include "paquet.h"

int nom_sur(const char *n)
{
    if (!*n || *n == '.' || strlen(n) > 40) return 0;
    for (; *n; n++) if (!isalnum(*n) && !strchr("._+-", *n)) return 0;
    return 1;
}
/* relatif, sans composant vide, "." ni ".." */
int chemin_sur(const char *c)
{
    if (!*c || *c == '/' || strlen(c) >= 200) return 0;
    for (const char *p = c; ; ) {
        size_t n = strcspn(p, "/");
        if (!n || (n == 1 && p[0] == '.') || (n == 2 && p[0] == '.' && p[1] == '.')) return 0;
        if (!p[n]) return 1;
        p += n + 1;
    }
}
int joint(char *r, size_t max, const char *a, const char *b)
{
    return (size_t)snprintf(r, max, "%s/%s", a, b) < max ? 0 : -1;
}
/* aucun dossier traverse sous la racine ne doit etre un lien symbolique */
int parents_surs(const char *racine, const char *chemin)
{
    char c[256], tout[512]; struct stat s;
    snprintf(c, sizeof c, "%s", chemin);
    for (char *p = strchr(c, '/'); p; p = strchr(p + 1, '/')) {
        *p = 0;
        if (joint(tout, sizeof tout, racine, c)) return 0;
        if (!lstat(tout, &s) && !S_ISDIR(s.st_mode)) return 0;
        *p = '/';
    }
    return 1;
}
