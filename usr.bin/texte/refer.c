/* refer -p base [fichier ...] : une citation ".[" mots-cles ".]" devient [n] ; les references sont listees
   a la fin, ou a l'endroit du mot-cle $LIST$. La base : des champs %A %T %J %D ..., fiches separees par une ligne vide. */
#include "texte.h"

#define FICHES 256
static char *fiches[FICHES], *citees[FICHES];
static int nf, nc, dans;
static char cles[512];
static char *attente;

static void charge(const char *nom)
{
    FILE *f = fopen(nom, "r");
    if (!f) { perror(nom); exit(1); }
    char *l = NULL, *fiche = NULL;
    size_t n = 0, k = 0;
    for (;;) {
        ssize_t r = getline(&l, &n, f);
        if (r > 0 && *l != '\n') {
            fiche = plus(fiche, k + r + 1);
            memcpy(fiche + k, l, r + 1);
            k += r;
            continue;
        }
        if (fiche && nf < FICHES) fiches[nf++] = fiche;
        fiche = NULL; k = 0;
        if (r < 0) break;
    }
    free(l);
    fclose(f);
}
static int contient(const char *t, const char *m)
{
    size_t n = strlen(m);
    for (; *t; t++) if (!strncasecmp(t, m, n)) return 1;
    return 0;
}
/* la premiere fiche qui contient tous les mots */
static char *cherche(const char *mots)
{
    for (int i = 0; i < nf; i++) {
        char t[512];
        snprintf(t, sizeof t, "%s", mots);
        int ok = 0;
        for (char *m = strtok(t, " \t\n"); m; m = strtok(NULL, " \t\n"))
            if (!(ok = contient(fiches[i], m))) break;
        if (ok) return fiches[i];
    }
    return NULL;
}
/* les champs d'une lettre, joints par ", " */
static void champ(const char *f, char lettre, int *premier)
{
    for (const char *p = f; p && *p; p = strchr(p, '\n'), p = p ? p + 1 : p) {
        if (p[0] != '%' || p[1] != lettre) continue;
        const char *d = p + 2;
        while (*d == ' ') d++;
        printf("%s%.*s", *premier ? "" : ", ", (int)strcspn(d, "\n"), d);
        *premier = 0;
    }
}
static void liste(void)
{
    for (int i = 0; i < nc; i++) {
        int premier = 1;
        printf(".br\n[%d] ", i + 1);
        for (const char *c = "ATBJRVINPCD"; *c; c++) champ(citees[i], *c, &premier);
        puts(".");
    }
    nc = 0;
}
/* la ligne qui precede une citation attend son numero */
static void vide(void) { if (attente) puts(attente), free(attente), attente = NULL; }
static void une_ligne(char *s)
{
    if (dans) {
        if (strncmp(s, ".]", 2)) { size_t n = strlen(cles); snprintf(cles + n, sizeof cles - n, " %s", s); return; }
        dans = 0;
        if (strstr(cles, "$LIST$")) { vide(); liste(); return; }
        char *f = cherche(cles);
        if (!f) { vide(); dprintf(2, "refer: aucune reference pour%s\n", cles); return; }
        int k = 0;
        while (k < nc && citees[k] != f) k++;
        if (k == nc) citees[nc++] = f;
        printf("%s [%d]\n", attente ? attente : "", k + 1);
        free(attente); attente = NULL;
        return;
    }
    if (!strncmp(s, ".[", 2)) { dans = 1; cles[0] = 0; return; }
    vide();
    attente = strdup(s);
}
int cmd_refer(int ac, char **av)
{
    int i = 1;
    for (; i + 1 < ac && !strcmp(av[i], "-p"); i += 2) charge(av[i + 1]);
    if (!nf) { dprintf(2, "usage: refer -p base [fichier ...]\n"); return 2; }
    int r = sur_entrees(ac, av, i, une_ligne);
    vide();
    liste();
    return r;
}
