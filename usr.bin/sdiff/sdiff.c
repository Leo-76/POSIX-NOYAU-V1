/* sdiff [-sl] [-w largeur] fichier1 fichier2 : les deux fichiers cote a cote. Au milieu : | ligne
   changee, < seulement a gauche, > seulement a droite. -s tait les lignes egales, -l n'en montre
   que la gauche. Table de la plus longue suite commune : 4000 lignes par fichier au plus. */
#include <libc.h>

#define MAX 4000
struct texte { char **l; int n; };
static int largeur = 80, tait, gauche_seule, demi;

static int lit(const char *nom, struct texte *t)
{
    FILE *f = strcmp(nom, "-") ? fopen(nom, "r") : stdin;
    if (!f) { perror(nom); return -1; }
    char *l = NULL;
    size_t c = 0;
    ssize_t n;
    t->l = malloc(MAX * sizeof *t->l);
    while (t->l && (n = getline(&l, &c, f)) > 0) {
        if (l[n - 1] == '\n') l[n - 1] = 0;
        if (t->n == MAX || !(t->l[t->n] = strdup(l))) { dprintf(2, "sdiff: %s : trop long\n", nom); return -1; }
        t->n++;
    }
    free(l);
    if (f != stdin) fclose(f);
    return t->l ? 0 : -1;
}

static void colonne(const char *s)
{
    int c = 0;
    for (; s && *s; s++) {
        int w = *s == '\t' ? 8 - c % 8 : 1;
        if (c + w > demi) break;
        if (*s == '\t') for (int k = 0; k < w; k++) putchar(' ');
        else putchar(*s);
        c += w;
    }
    while (c++ < demi) putchar(' ');
}

static void ligne(const char *g, char signe, const char *d)
{
    colonne(g);
    printf(" %c", signe);
    if (d) printf(" %s", d);
    putchar('\n');
}

int main(int ac, char **av)
{
    int c;
    while ((c = getopt(ac, av, "slw:")) != -1) {
        if (c == 's') tait = 1;
        else if (c == 'l') gauche_seule = 1;
        else if (c == 'w' && atoi(optarg) >= 10) largeur = atoi(optarg);
        else goto usage;
    }
    if (ac - optind != 2) goto usage;
    struct texte a = { 0 }, b = { 0 };
    if (lit(av[optind], &a) || lit(av[optind + 1], &b)) return 2;
    demi = (largeur - 3) / 2;
    unsigned short *t = calloc((size_t)(a.n + 1) * (b.n + 1), sizeof *t);
    if (!t) { dprintf(2, "sdiff: memoire insuffisante\n"); return 2; }
#define T(i, j) t[(size_t)(i) * (b.n + 1) + (j)]
    for (int i = a.n - 1; i >= 0; i--)
        for (int j = b.n - 1; j >= 0; j--)
            T(i, j) = !strcmp(a.l[i], b.l[j]) ? T(i + 1, j + 1) + 1 : T(i + 1, j) > T(i, j + 1) ? T(i + 1, j) : T(i, j + 1);
    int i = 0, j = 0, differe = 0;
    while (i < a.n || j < b.n) {
        if (i < a.n && j < b.n && !strcmp(a.l[i], b.l[j])) {
            if (!tait) ligne(a.l[i], ' ', gauche_seule ? NULL : b.l[j]);
            i++, j++;
            continue;
        }
        /* un bloc de differences : les lignes sont appariees tant qu'il en reste des deux cotes */
        int x = i, y = j;
        while (x < a.n || y < b.n) {
            if (x < a.n && y < b.n && !strcmp(a.l[x], b.l[y])) break;
            if (y >= b.n || (x < a.n && T(x + 1, y) >= T(x, y + 1))) x++; else y++;
        }
        differe = 1;
        while (i < x || j < y) {
            if (i < x && j < y) ligne(a.l[i++], '|', b.l[j++]);
            else if (i < x) ligne(a.l[i++], '<', NULL);
            else ligne("", '>', b.l[j++]);
        }
    }
    return differe;
usage:
    dprintf(2, "usage: sdiff [-sl] [-w largeur] fichier1 fichier2\n");
    return 2;
}
