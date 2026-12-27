/* c17 : compilateur d'un sous-ensemble du C, ecrit pour ce systeme */
#include <libc.h>
#include <posix.h>
#include <fcntl.h>
#include "../elf64.h"
#include "c17_pp.h"
#include "c17_cc.h"
#include "c17_gen.h"
#include "c17_ld.h"

#ifndef BIBLIOTHEQUE
#define BIBLIOTHEQUE "/usr/lib/c17.o"
#endif

static unsigned char *lit_binaire(const char *nom, size_t *n)
{
    int f = open(nom, O_RDONLY);
    if (f < 0) { perror(nom); exit(1); }
    size_t cap = 65536, l = 0;
    unsigned char *b = malloc(cap);
    ssize_t k;
    while (b && (k = read(f, b + l, cap - l)) > 0) if ((l += k) == cap) b = realloc(b, cap *= 2);
    close(f);
    if (!b) { fputs("c17: memoire insuffisante\n", stderr); exit(1); }
    *n = l;
    return b;
}
static const char *defs[128];
static int ndefs;
static void prepare_macros(void)
{
    static const char *fixes[][2] = { { "__STDC__", "1" }, { "__STDC_VERSION__", "201710L" }, { "__STDC_HOSTED__", "1" }, { "__x86_64__", "1" }, { "__LP64__", "1" },
        { "__c17__", "1" }, { "__WINT_TYPE__", "unsigned int" }, { "__SIZE_TYPE__", "unsigned long" }, { "__WCHAR_TYPE__", "int" }, { "__WCHAR_MAX__", "2147483647" }, { "__INT_MAX__", "2147483647" }, { "__STDC_NO_ATOMICS__", "1" }, { "__STDC_NO_COMPLEX__", "1" }, { "__STDC_NO_THREADS__", "1" }, { "__STDC_NO_VLA__", "1" } };
    for (unsigned i = 0; i < sizeof fixes / sizeof *fixes; i++) definis_texte(fixes[i][0], fixes[i][1]);
    pose_macro("__LINE__")->special = 1;
    pose_macro("__FILE__")->special = 2;
    for (int i = 0; i < ndefs; i++) {
        const char *d = defs[i];
        if (d[0] == 'U') { retire_macro(d + 1); continue; }
        const char *e = strchr(d + 1, '=');
        definis_texte(e ? copie(d + 1, e - d - 1) : d + 1, e ? e + 1 : "1");
    }
}
/* prend dans une archive les membres qui definissent un symbole encore attendu */
static int tire_archive(const char *nom, Objet **objets, int no, int max)
{
    size_t n;
    unsigned char *d = lit_binaire(nom, &n);
    Archive a = { 0 };
    if (ar_decode(d, n, &a) <= 0) erreur_en(nom, 0, "archive illisible");
    char *pris = zalloc(a.n);
    for (int encore = 1; encore; ) {
        encore = 0;
        for (int k = 0; k < a.n; k++) {
            Membre_ar *m = &a.m[k];
            if (pris[k] || !elf_valide(m->d, m->taille) || ((Ehdr *)m->d)->type != 1) continue;
            Sortie noms = { 0 };
            unsigned nb = 0, cap = 0;
            unsigned long *ou = NULL;
            ar_symboles(m->d, m->taille, &noms, &nb, &ou, &cap, k);
            const char *x = (char *)noms.p;
            int utile = 0;
            for (unsigned i = 0; i < nb && !utile; i++, x += strlen(x) + 1) utile = reclame(objets, no, x);
            if (!utile) continue;
            if (no >= max) erreur_en(nom, 0, "trop d'objets");
            objets[no++] = lit_objet(m->nom, m->d, m->taille, 0);
            pris[k] = 1; encore = 1;
        }
    }
    return no;
}
/* un fichier source donne un objet (ou sa forme preprocessee) */
static void compile(const char *nom, Tampon *objet, FILE *pre)
{
    memset(macros, 0, sizeof macros);
    nune_fois = 0;
    prepare_macros();
    char *src = lit_fichier(nom);
    if (!src) { perror(nom); exit(1); }
    Mot *m = preprocesse(decoupe(nom, src));
    if (pre) {
        int ligne = 0;
        for (; m->genre != T_FIN; m = m->s) {
            if (m->debut && ligne) fputc('\n', pre); else if (ligne) fputc(' ', pre);
            fputs(m->t, pre); ligne = 1;
        }
        fputc('\n', pre);
        return;
    }
    for (int i = 0; i < NSEC; i++) sec[i].n = 0, nrelocs[i] = 0;
    nsyms = 0; taille_bss = 0; compteur = 0;
    unite(m);
    ecrit_objet(objet);
}
static void usage(void)
{
    fputs("usage: c17 [-c|-E] [-o sortie] [-D nom[=valeur]] [-U nom] [-I dossier] [-g] [-s] [-O n] [-l bibliotheque] [-L dossier] fichier.c|fichier.o ...\n", stderr);
    exit(2);
}
int main(int ac, char **av)
{
    const char *sortie = NULL, *entrees[64];
    int ne = 0, seulement_objet = 0, seulement_pre = 0, nL = 0;
    const char *dL[17];
    for (int i = 1; i < ac; i++) {
        char *a = av[i];
        if (a[0] != '-' || !a[1]) { if (ne >= 64) usage(); entrees[ne++] = a; continue; }
        char o = a[1];
        if (strchr("cEgs", o) && !a[2]) { seulement_objet |= o == 'c'; seulement_pre |= o == 'E'; continue; }
        if (o == 'O') { if (!a[2] && i + 1 < ac && isdigit((unsigned char)av[i + 1][0]) && !av[i + 1][1]) i++; continue; }
        if (!strchr("oDUIlLBG", o)) usage();
        const char *v = a[2] ? a + 2 : ++i < ac ? av[i] : NULL;
        if (!v) usage();
        if (o == 'o') sortie = v;
        else if (o == 'D' || o == 'U') { if (ndefs >= 128) usage(); char *d = zalloc(strlen(v) + 2); d[0] = o; strcpy(d + 1, v); defs[ndefs++] = d; }
        else if (o == 'I') { if (nchemins >= 15) usage(); chemins[nchemins++] = v; }
        else if (o == 'L') { if (nL >= 16) usage(); dL[nL++] = v; }
        else if (o == 'l') { if (ne >= 64) usage(); entrees[ne++] = zalloc(strlen(v) + 3); strcpy((char *)entrees[ne - 1], "-l"); strcpy((char *)entrees[ne - 1] + 2, v); }
    }
    if (!ne || (sortie && (seulement_objet || seulement_pre) && ne > 1)) usage();
    chemins[nchemins++] = "/usr/include";
    Objet *objets[512];
    int no = 0;
    for (int i = 0; i < ne; i++) {
        const char *nom = entrees[i];
        if (!strncmp(nom, "-l", 2)) {               /* -lx : libx.a, sauf ce que porte la bibliotheque du systeme */
            const char *v = nom + 2;
            if (!strcmp(v, "c") || !strcmp(v, "m") || !strcmp(v, "pthread") || !strcmp(v, "rt") || !strcmp(v, "xnet") || seulement_objet || seulement_pre) continue;
            char chemin[512];
            int trouve = 0;
            dL[nL] = "/usr/lib";
            for (int k = 0; k <= nL && !trouve; k++) { snprintf(chemin, sizeof chemin, "%s/lib%s.a", dL[k], v); trouve = !access(chemin, R_OK); }
            if (!trouve) { fprintf(stderr, "c17: bibliotheque inconnue : %s\n", v); return 1; }
            no = tire_archive(copie(chemin, strlen(chemin)), objets, no, 510);
            continue;
        }
        size_t l = strlen(nom);
        if (l > 2 && !strcmp(nom + l - 2, ".a")) { if (!seulement_objet && !seulement_pre) no = tire_archive(nom, objets, no, 510); continue; }
        int c = (l > 2 && !strcmp(nom + l - 2, ".c")) || !strcmp(nom, "-") || (l > 2 && !strcmp(nom + l - 2, ".i"));
        if (seulement_pre) {
            FILE *f = sortie ? fopen(sortie, "w") : stdout;
            if (!f) { perror(sortie); return 1; }
            compile(nom, NULL, f);
            if (f != stdout) fclose(f);
            continue;
        }
        if (c) {
            Tampon t = { 0 };
            compile(nom, &t, NULL);
            if (seulement_objet) {
                char defaut[256];
                const char *b = strrchr(nom, '/');
                b = b ? b + 1 : nom;
                snprintf(defaut, sizeof defaut, "%.*so", (int)strlen(b) - 1, b);
                const char *s = sortie ? sortie : defaut;
                int f = open(s, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                if (f < 0 || write(f, t.p, t.n) != (long)t.n || close(f)) { perror(s); return 1; }
            } else objets[no++] = lit_objet(nom, t.p, t.n, 0);
        } else if (l > 2 && !strcmp(nom + l - 2, ".o")) {
            if (seulement_objet) continue;
            size_t n;
            unsigned char *d = lit_binaire(nom, &n);
            objets[no++] = lit_objet(nom, d, n, 0);
        } else { fprintf(stderr, "c17: %s : genre de fichier non gere\n", nom); return 1; }
    }
    if (seulement_objet || seulement_pre) return 0;
    size_t n;
    unsigned char *d = lit_binaire(BIBLIOTHEQUE, &n);
    objets[no++] = lit_objet(BIBLIOTHEQUE, d, n, 1);
    lie(objets, no, sortie ? sortie : "a.out");
    return 0;
}
