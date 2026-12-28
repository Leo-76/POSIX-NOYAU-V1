/* rs [-tTj] [-c c] [-C c] [-g ecart] [-w largeur] [lignes [colonnes]] : remet en tableau les mots lus */
#include "libc.h"

static char **m;
static size_t n, cap, *debuts, nl, capl;

static void *agrandit(void *p, size_t nb, size_t taille)
{
    if (!(p = realloc(p, nb * taille))) { dprintf(2, "rs: memoire insuffisante\n"); exit(1); }
    return p;
}
static int usage(void)
{
    dprintf(2, "usage: rs [-tTj] [-c c] [-C c] [-g ecart] [-w largeur] [lignes [colonnes]]\n");
    return 1;
}

int main(int ac, char **av)
{
    int i = 1, en_colonnes = 0, transpose = 0, droite = 0, ecart = 2, largeur = 80, entree = 0, sortie = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char o = av[i][1];
        if (strchr("tTj", o) && !av[i][2]) {
            if (o == 't') en_colonnes = 1; else if (o == 'T') transpose = 1; else droite = 1;
            continue;
        }
        const char *v = av[i][2] ? av[i] + 2 : i + 1 < ac ? av[++i] : NULL;
        if (!v) return usage();
        if (o == 'c') entree = (unsigned char)*v;
        else if (o == 'C') sortie = (unsigned char)*v;
        else if (o == 'g') ecart = atoi(v);
        else if (o == 'w') largeur = atoi(v);
        else return usage();
    }
    if (ac - i > 2 || ecart < 0 || largeur < 1) return usage();
    long lignes = i < ac ? atol(av[i]) : 0, colonnes = i + 1 < ac ? atol(av[i + 1]) : 0;
    if (lignes < 0 || colonnes < 0 || lignes > 100000 || colonnes > 100000) return usage();

    char *ligne = NULL; size_t taille = 0; ssize_t lu;
    while ((lu = getline(&ligne, &taille, stdin)) > 0) {
        if (ligne[lu - 1] == '\n') ligne[--lu] = 0;
        if (nl == capl) debuts = agrandit(debuts, capl = capl ? 2 * capl : 64, sizeof *debuts);
        debuts[nl++] = n;
        for (char *p = ligne; ; ) {
            if (!entree) while (*p == ' ' || *p == '\t') p++;
            if (!*p) break;
            char *q = p;
            while (*q && (entree ? *q != entree : *q != ' ' && *q != '\t')) q++;
            int reste = *q != 0;
            *q = 0;
            if (n == cap) m = agrandit(m, cap = cap ? 2 * cap : 64, sizeof *m);
            if (!(m[n++] = strdup(p))) return 1;
            if (!reste) break;
            p = q + 1;
        }
    }
    if (!n) return 0;

    if (transpose) {                            /* les lignes lues deviennent les colonnes */
        size_t large = 0;
        for (size_t l = 0; l < nl; l++) {
            size_t c = (l + 1 < nl ? debuts[l + 1] : n) - debuts[l];
            if (c > large) large = c;
        }
        lignes = large; colonnes = nl;
    } else {
        if (!lignes && !colonnes) {
            size_t max = 1;
            for (size_t k = 0; k < n; k++) if (strlen(m[k]) > max) max = strlen(m[k]);
            colonnes = (largeur + ecart) / (max + ecart);
            if (!colonnes) colonnes = 1;
        }
        if (!colonnes) colonnes = (n + lignes - 1) / lignes;
        if (!lignes) lignes = (n + colonnes - 1) / colonnes;
    }
    if ((double)lignes * colonnes > 1000000) { dprintf(2, "rs: tableau trop grand\n"); return 1; }
    char **t = agrandit(NULL, lignes * colonnes, sizeof *t);
    for (long k = 0; k < lignes * colonnes; k++) t[k] = NULL;
    if (transpose)
        for (size_t l = 0; l < nl; l++) {
            size_t c = (l + 1 < nl ? debuts[l + 1] : n) - debuts[l];
            for (size_t k = 0; k < c; k++) t[k * colonnes + l] = m[debuts[l] + k];
        }
    else
        for (long k = 0; k < lignes * colonnes && (size_t)k < n; k++)
            t[en_colonnes ? (k % lignes) * colonnes + k / lignes : k] = m[k];
    int *w = agrandit(NULL, colonnes, sizeof *w);
    for (long c = 0; c < colonnes; c++) {
        w[c] = 0;
        for (long l = 0; l < lignes; l++) {
            char *s = t[l * colonnes + c];
            if (s && (int)strlen(s) > w[c]) w[c] = strlen(s);
        }
    }
    for (long l = 0; l < lignes; l++) {
        for (long c = 0; c < colonnes; c++) {
            const char *s = t[l * colonnes + c] ? t[l * colonnes + c] : "";
            int dernier = c == colonnes - 1;
            if (sortie) { if (c) putchar(sortie); fputs(s, stdout); continue; }
            if (droite) printf("%*s", w[c], s);
            else if (dernier) fputs(s, stdout);
            else printf("%-*s", w[c], s);
            if (!dernier) printf("%*s", ecart, "");
        }
        putchar('\n');
        if (ferror(stdout)) return 1;
    }
    return fflush(stdout) ? 1 : 0;
}
