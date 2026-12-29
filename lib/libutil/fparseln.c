#include <libutil.h>

/* le caractere t[i] est-il precede d'un nombre impair d'echappements ? */
static int echappe(const char *t, size_t i, char esc)
{
    size_t n = 0;
    while (esc && i > n && t[i - n - 1] == esc) n++;
    return n & 1;
}

/* retire les echappements demandes par les drapeaux ; rend la nouvelle longueur */
static size_t retire(char *t, size_t n, const char d[3], int drapeaux)
{
    size_t r = 0, w = 0;
    while (r < n) {
        if (d[0] && t[r] == d[0] && r + 1 < n) {
            char c = t[r + 1];
            int quoi = c == d[0] ? FPARSELN_UNESCESC : d[1] && c == d[1] ? FPARSELN_UNESCCONT
                     : d[2] && c == d[2] ? FPARSELN_UNESCCOMM : FPARSELN_UNESCREST;
            if (!(drapeaux & quoi)) t[w++] = t[r];
            t[w++] = c;
            r += 2;
        } else t[w++] = t[r++];
    }
    t[w] = 0;
    return w;
}

char *fparseln(FILE *f, size_t *longueur, size_t *numero, const char delim[3], int drapeaux)
{
    static const char ordinaires[3] = { '\\', '\\', '#' };
    const char *d = delim ? delim : ordinaires;
    char *ligne = NULL, *total = NULL;
    size_t place = 0, n = 0;
    ssize_t lu;
    int suite = 1;
    while (suite && (lu = getline(&ligne, &place, f)) >= 0) {
        if (numero) ++*numero;
        size_t l = lu;
        if (l && ligne[l - 1] == '\n') l--;
        suite = 0;
        for (size_t i = 0; d[2] && i < l; i++)
            if (ligne[i] == d[2] && !echappe(ligne, i, d[0])) { l = i; goto copie; }   /* le reste est ignore */
        if (l && d[1] && ligne[l - 1] == d[1] && !echappe(ligne, l - 1, d[0])) l--, suite = 1;
copie:;
        char *plus = realloc(total, n + l + 1);
        if (!plus) { free(total); free(ligne); return NULL; }
        total = plus;
        memcpy(total + n, ligne, l);
        n += l;
        total[n] = 0;
    }
    free(ligne);
    if (!total) return NULL;
    if (drapeaux & FPARSELN_UNESCALL) n = retire(total, n, d, drapeaux);
    if (longueur) *longueur = n;
    return total;
}
