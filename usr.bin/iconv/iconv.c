/* iconv : convertir des fichiers d'un jeu de caracteres a un autre */
#include "libc.h"
#include <posix.h>
#include <iconv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

static int convertit(iconv_t c, int f, const char *nom, int muet)
{
    static char entree[4096], sortie[16384];
    size_t reste = 0;
    int statut = 0;
    for (;;) {
        ssize_t lu = read(f, entree + reste, sizeof entree - reste);
        if (lu < 0) { perror(nom); return 1; }
        char *e = entree;
        size_t ne = reste + lu;
        while (ne) {
            char *s = sortie;
            size_t ns = sizeof sortie;
            size_t r = iconv(c, &e, &ne, &s, &ns);
            int erreur = r == (size_t)-1 ? errno : 0;
            if (write(1, sortie, s - sortie) != s - sortie) { perror("iconv"); return 1; }
            if (erreur == E2BIG) continue;
            if (erreur == EINVAL && lu) break;          /* caractere coupe : la suite arrive */
            if (erreur) {
                if (ne) { if (!muet) fprintf(stderr, "iconv : %s : sequence invalide\n", nom); return 1; }
                statut = 1;                             /* -c : des caracteres ont ete omis */
            }
        }
        if (!lu) return statut;
        memmove(entree, e, ne);
        reste = ne;
    }
}
/* -f et -t contenant un '/' : des fichiers charmap ; la conversion suit les noms symboliques */
struct corr { char nom[32]; unsigned char o[4]; int n; };
struct jeu { struct corr *c; int n; };
static int charmap_lit(const char *chemin, struct jeu *j)
{
    FILE *f = fopen(chemin, "r");
    if (!f) { perror(chemin); return -1; }
    char l[256], com = '#', ech = '\\';
    int dans = 0, cap = 0;
    while (fgets(l, sizeof l, f)) {
        char a[32], b[64];
        if (*l == com || sscanf(l, "%31s %63s", a, b) < 1) continue;
        if (!strcmp(a, "<comment_char>")) com = *b;
        else if (!strcmp(a, "<escape_char>")) ech = *b;
        else if (!strcmp(a, "CHARMAP")) dans = 1;
        else if (!strcmp(a, "END")) dans = 0;
        else if (dans && *a == '<') {
            struct corr x = { .n = 0 };
            strcpy(x.nom, a);
            for (char *p = b; *p == ech && p[1] && x.n < 4;) {
                int base = p[1] == 'd' ? 10 : p[1] == 'x' ? 16 : 8;
                char *fin;
                x.o[x.n++] = strtol(p + (base == 8 ? 1 : 2), &fin, base);
                p = fin;
            }
            if (!x.n) continue;
            if (j->n == cap) j->c = realloc(j->c, (cap = cap * 2 + 128) * sizeof *j->c);
            j->c[j->n++] = x;
        }
    }
    fclose(f);
    if (!j->n) fprintf(stderr, "iconv : %s : aucune correspondance\n", chemin);
    return j->n ? 0 : -1;
}
static int par_charmaps(const struct jeu *de, const struct jeu *vers, int f, const char *nom, int omet, int muet)
{
    static unsigned char b[4096];
    size_t n = 0;
    int statut = 0;
    for (;;) {
        ssize_t lu = read(f, b + n, sizeof b - n);
        if (lu < 0) { perror(nom); return 1; }
        n += lu;
        size_t i = 0;
        while (i < n && (n - i >= 4 || !lu)) {
            const struct corr *s = NULL, *d = NULL;
            for (int k = 0; k < de->n; k++)             /* la plus longue suite d'octets connue */
                if ((size_t)de->c[k].n <= n - i && !memcmp(de->c[k].o, b + i, de->c[k].n) && (!s || de->c[k].n > s->n)) s = &de->c[k];
            for (int k = 0; s && k < vers->n; k++) if (!strcmp(vers->c[k].nom, s->nom)) { d = &vers->c[k]; break; }
            if (d) { if (write(1, d->o, d->n) != d->n) { perror("iconv"); return 1; } }
            else {
                statut = 1;
                if (!omet) { if (!muet) fprintf(stderr, "iconv : %s : sequence invalide\n", nom); return 1; }
            }
            i += s ? s->n : 1;
        }
        memmove(b, b + i, n - i);
        n -= i;
        if (!lu) return statut;
    }
}
int main(int argc, char **argv)
{
    const char *de = "", *vers = "";
    int omet = 0, muet = 0, o, statut = 0;
    while ((o = getopt(argc, argv, "cslf:t:")) != -1)
        switch (o) {
        case 'c': omet = 1; break;
        case 's': muet = 1; break;
        case 'l': puts("ASCII\nLATIN1\nUTF-8\nUTF-16LE\nUTF-16BE\nUTF-32LE\nUTF-32BE"); return 0;
        case 'f': de = optarg; break;
        case 't': vers = optarg; break;
        default: fputs("usage : iconv [-cs] -f de -t vers [fichier...]\n", stderr); return 2;
        }
    if (strchr(de, '/') || strchr(vers, '/')) {
        if (!strchr(de, '/') || !strchr(vers, '/')) { fputs("iconv : deux fichiers charmap, ou deux noms de jeux\n", stderr); return 2; }
        struct jeu a = { 0, 0 }, b = { 0, 0 };
        if (charmap_lit(de, &a) || charmap_lit(vers, &b)) return 2;
        if (optind == argc) return par_charmaps(&a, &b, 0, "entree", omet, muet);
        for (; optind < argc; optind++) {
            int f = strcmp(argv[optind], "-") ? open(argv[optind], O_RDONLY) : 0;
            if (f < 0) { perror(argv[optind]); statut = 1; continue; }
            statut |= par_charmaps(&a, &b, f, argv[optind], omet, muet);
            if (f) close(f);
        }
        return statut;
    }
    if (!*de || !*vers) {                       /* le jeu absent est celui de la locale */
        setlocale(LC_ALL, "");
        const char *local = MB_CUR_MAX > 1 ? "UTF-8" : "ASCII";
        if (!*de) de = local;
        if (!*vers) vers = local;
    }
    char cible[64];
    snprintf(cible, sizeof cible, "%s%s", vers, omet ? "//IGNORE" : "");
    iconv_t c = iconv_open(cible, de);
    if (c == (iconv_t)-1) { fputs("iconv : jeu de caracteres inconnu (voir iconv -l)\n", stderr); return 2; }
    if (optind == argc) return convertit(c, 0, "entree", muet);
    for (; optind < argc; optind++) {
        int f = strcmp(argv[optind], "-") ? open(argv[optind], O_RDONLY) : 0;
        if (f < 0) { perror(argv[optind]); statut = 1; continue; }
        statut |= convertit(c, f, argv[optind], muet);
        if (f) close(f);
    }
    return statut;
}
