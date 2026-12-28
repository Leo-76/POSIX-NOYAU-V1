/* gencat catalogue fichier... : ajoute ou remplace des messages dans un catalogue */
#include "libc.h"
#include <catalogue.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static struct message { unsigned jeu, numero; char *texte; } *m;
static size_t n, place;

static void oublie(unsigned jeu, unsigned numero)       /* numero 0 : tout le jeu */
{
    size_t j = 0;
    for (size_t i = 0; i < n; i++)
        if (m[i].jeu == jeu && (!numero || m[i].numero == numero)) free(m[i].texte);
        else m[j++] = m[i];
    n = j;
}
static void ajoute(unsigned jeu, unsigned numero, const char *texte)
{
    oublie(jeu, numero);
    if (n == place && !(m = realloc(m, (place = place * 2 + 32) * sizeof *m))) exit(2);
    m[n++] = (struct message){ jeu, numero, strdup(texte) };
}
static void charge(const char *nom)
{
    FILE *f = fopen(nom, "r");
    if (!f) return;                     /* nouveau catalogue */
    unsigned tete[2];
    struct cat_entree e;
    static char t[2048];
    if (fread(tete, sizeof tete, 1, f) != 1 || tete[0] != CAT_MARQUE) { fprintf(stderr, "gencat : %s n'est pas un catalogue\n", nom); exit(1); }
    for (unsigned i = 0; i < tete[1]; i++) {
        if (fseek(f, sizeof tete + i * sizeof e, SEEK_SET) || fread(&e, sizeof e, 1, f) != 1 || fseek(f, e.decalage, SEEK_SET)) exit(1);
        size_t l = 0;
        for (int c; l + 1 < sizeof t && (c = getc(f)) > 0; ) t[l++] = c;
        t[l] = 0;
        ajoute(e.jeu, e.numero, t);
    }
    fclose(f);
}
/* une ligne logique : un \ en fin de ligne la prolonge ; 0 a la fin du fichier */
static int ligne(FILE *f, char *l, size_t taille)
{
    size_t k = 0;
    int c;
    while ((c = getc(f)) != EOF) {
        if (c == '\n') {
            size_t b = 0;
            while (b < k && l[k - 1 - b] == '\\') b++;
            if (b % 2) { k--; continue; }
            break;
        }
        if (k + 1 < taille) l[k++] = c;
    }
    l[k] = 0;
    return c != EOF || k;
}
/* traite les echappements et, s'il y en a un, le caractere qui entoure le texte */
static void decode(char *d, const char *s, int entoure)
{
    if (entoure && *s == entoure) s++; else entoure = 0;
    while (*s && *s != entoure) {
        if (*s != '\\' || !s[1]) { *d++ = *s++; continue; }
        s++;
        if (*s >= '0' && *s <= '7') {
            int v = 0;
            for (int i = 0; i < 3 && *s >= '0' && *s <= '7'; i++) v = v * 8 + *s++ - '0';
            *d++ = v;
            continue;
        }
        const char *p = strchr("ntvbrf", *s);
        *d++ = p ? "\n\t\v\b\r\f"[p - "ntvbrf"] : *s;
        s++;
    }
    *d = 0;
}
static int lit_source(FILE *f, const char *nom)
{
    static char l[2048], t[2048];
    unsigned jeu = 1;
    int entoure = 0, no = 0;
    while (ligne(f, l, sizeof l)) {
        char *p = l, *fin;
        no++;
        if (!*p) continue;
        if (*p == '$') {
            if (!strncmp(p, "$set ", 5)) jeu = strtoul(p + 5, NULL, 10);
            else if (!strncmp(p, "$delset ", 8)) oublie(strtoul(p + 8, NULL, 10), 0);
            else if (!strncmp(p, "$quote", 6)) { for (p += 6; *p == ' ' || *p == '\t'; p++) ; entoure = *p; }
            else if (p[1] && p[1] != ' ' && p[1] != '\t') goto faux;    /* sinon : commentaire */
            continue;
        }
        unsigned long numero = strtoul(p, &fin, 10);
        if (fin == p || !numero || !jeu || (*fin && *fin != ' ' && *fin != '\t')) goto faux;
        if (!*fin) { oublie(jeu, numero); continue; }                   /* numero seul : suppression */
        decode(t, fin + 1, entoure);
        ajoute(jeu, numero, t);
    }
    return 0;
faux:
    fprintf(stderr, "gencat : %s, ligne %d incomprise\n", nom, no);
    return 1;
}
static int ordre(const void *a, const void *b)
{
    const struct message *x = a, *y = b;
    if (x->jeu != y->jeu) return x->jeu < y->jeu ? -1 : 1;
    return x->numero < y->numero ? -1 : x->numero > y->numero;
}
int main(int argc, char **argv)
{
    if (argc < 3) { fputs("usage : gencat catalogue fichier...\n", stderr); return 2; }
    int vers_sortie = !strcmp(argv[1], "-");
    if (!vers_sortie) charge(argv[1]);
    for (int i = 2; i < argc; i++) {
        FILE *f = strcmp(argv[i], "-") ? fopen(argv[i], "r") : stdin;
        if (!f) { perror(argv[i]); return 1; }
        if (lit_source(f, argv[i])) return 1;
        if (f != stdin) fclose(f);
    }
    qsort(m, n, sizeof *m, ordre);
    FILE *s = vers_sortie ? stdout : fopen(argv[1], "w");
    if (!s) { perror(argv[1]); return 1; }
    unsigned tete[2] = { CAT_MARQUE, n };
    struct cat_entree e;
    unsigned decalage = sizeof tete + n * sizeof e;
    fwrite(tete, sizeof tete, 1, s);
    for (size_t i = 0; i < n; i++) {
        e = (struct cat_entree){ m[i].jeu, m[i].numero, decalage };
        fwrite(&e, sizeof e, 1, s);
        decalage += strlen(m[i].texte) + 1;
    }
    for (size_t i = 0; i < n; i++) fwrite(m[i].texte, strlen(m[i].texte) + 1, 1, s);
    if (fflush(s) || ferror(s)) { perror(argv[1]); return 1; }
    return 0;
}
