/* column [-tx] [-s separateurs] [-c largeur] [fichier...] : mise en colonnes */
#include "libc.h"

static char **l;
static size_t n, cap;

static void *plus(void *p, size_t t)
{
    if (!(p = realloc(p, t))) { dprintf(2, "column: memoire insuffisante\n"); exit(1); }
    return p;
}
static void lit(FILE *f)
{
    char *s = NULL; size_t t = 0; ssize_t k;
    while ((k = getline(&s, &t, f)) > 0) {
        if (s[k - 1] == '\n') s[--k] = 0;
        if (!s[strspn(s, " \t")]) continue;             /* les lignes vides sont passees */
        if (n == cap) l = plus(l, (cap = cap ? 2 * cap : 64) * sizeof *l);
        if (!(l[n++] = strdup(s))) exit(1);
    }
}

#define COLS 64
int main(int ac, char **av)
{
    int i = 1, tableau = 0, travers = 0, largeur = 80, erreur = 0;
    const char *sep = " \t";
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-t")) tableau = 1;
        else if (!strcmp(av[i], "-x")) travers = 1;
        else if (!strcmp(av[i], "-s") && i + 1 < ac) sep = av[++i];
        else if (!strcmp(av[i], "-c") && i + 1 < ac && atoi(av[i + 1]) > 0) largeur = atoi(av[++i]);
        else { dprintf(2, "usage: column [-tx] [-s separateurs] [-c largeur] [fichier...]\n"); return 1; }
    }
    if (i == ac) lit(stdin);
    for (; i < ac; i++) {
        FILE *f = fopen(av[i], "r");
        if (!f) { perror(av[i]); erreur = 1; continue; }
        lit(f);
        fclose(f);
    }
    if (!n) return erreur;
    if (tableau) {
        static int w[COLS];
        char *(*m)[COLS] = plus(NULL, n * sizeof *m);
        for (size_t r = 0; r < n; r++) {
            char *p = l[r];
            for (int c = 0; c < COLS; c++) {
                p += strspn(p, sep);
                m[r][c] = *p ? p : NULL;
                if (!*p) continue;
                p += strcspn(p, sep);
                if (*p) *p++ = 0;
                if ((int)strlen(m[r][c]) > w[c]) w[c] = strlen(m[r][c]);
            }
        }
        for (size_t r = 0; r < n; r++) {
            for (int c = 0; c < COLS && m[r][c]; c++) {
                if (c + 1 < COLS && m[r][c + 1]) printf("%-*s  ", w[c], m[r][c]);
                else fputs(m[r][c], stdout);
            }
            putchar('\n');
        }
    } else {
        int max = 0;
        for (size_t r = 0; r < n; r++) if ((int)strlen(l[r]) > max) max = strlen(l[r]);
        size_t nc = (largeur + 2) / (max + 2);
        if (!nc) nc = 1;
        size_t nl = (n + nc - 1) / nc;
        for (size_t r = 0; r < nl; r++) {
            for (size_t c = 0; c < nc; c++) {
                size_t k = travers ? r * nc + c : c * nl + r;
                if (k >= n) break;
                size_t suivant = travers ? k + 1 : k + nl;
                if (c + 1 < nc && suivant < n) printf("%-*s  ", max, l[k]);
                else fputs(l[k], stdout);
            }
            putchar('\n');
        }
    }
    return fflush(stdout) ? 1 : erreur;
}
