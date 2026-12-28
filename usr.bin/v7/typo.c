/* typo : fautes probables d'apres les statistiques du texte lui-meme, sans dictionnaire. Un mot est
   suspect quand ses suites de trois lettres sont rares dans le reste du document. */
#include "v7outils.h"
#include <math.h>

#define ALPHA 27
struct mot { char *s; int fois; double note; };
static struct mot *mots;
static int nb;
static unsigned tri[ALPHA][ALPHA][ALPHA];

static void ajoute(const char *s)
{
    for (int i = 0; i < nb; i++) if (!strcmp(mots[i].s, s)) { mots[i].fois++; return; }
    if (nb >= 20000) return;
    mots = plus(mots, (nb + 1) * sizeof *mots);
    mots[nb++] = (struct mot){ strdup(s), 1, 0 };
}
static void releve(FILE *f)
{
    char s[64];
    int c, n = 0;
    do {
        c = getc(f);
        if (c != EOF && isalpha(c) && n < 62) s[n++] = c | 32;
        else if (n) { s[n] = 0; if (n > 2) ajoute(s); n = 0; }
    } while (c != EOF);
}
static int code(const char *s, int i, int n) { return i < 0 || i >= n ? 0 : s[i] - 'a' + 1; }
static int ordre(const void *a, const void *b)
{
    const struct mot *x = a, *y = b;
    if (x->note != y->note) return x->note < y->note ? 1 : -1;
    return strcmp(x->s, y->s);
}
COMMANDE(typo)
{
    int r = sur_fichiers(ac, av, 1, releve);
    for (int m = 0; m < nb; m++) {
        int n = strlen(mots[m].s);
        for (int i = -1; i < n - 1; i++) tri[code(mots[m].s, i, n)][code(mots[m].s, i + 1, n)][code(mots[m].s, i + 2, n)] += mots[m].fois;
    }
    for (int m = 0; m < nb; m++) {
        int n = strlen(mots[m].s), k = 0;
        double total = 0;
        for (int i = -1; i < n - 1; i++, k++) {
            /* ce que le reste du texte sait de cette suite : on retire le mot lui-meme */
            unsigned v = tri[code(mots[m].s, i, n)][code(mots[m].s, i + 1, n)][code(mots[m].s, i + 2, n)];
            v = v > (unsigned)mots[m].fois ? v - mots[m].fois : 0;
            total += 1.0 / (1 + v);
        }
        mots[m].note = total / k / sqrt(mots[m].fois);
    }
    qsort(mots, nb, sizeof *mots, ordre);
    for (int m = 0; m < nb && m < 20; m++) printf("%3d %s\n", (int)(mots[m].note * 99), mots[m].s);
    return r;
}
