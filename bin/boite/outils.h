/* Utilitaires POSIX courants (versions reduites aux options usuelles), inclus par boite.c */
#include <regex.h>

/* lit un flux ligne a ligne, sans limite de longueur ; 0 a la fin */
static int ligne_de(FILE *f, char **l, size_t *cap)
{
    size_t n = 0; int c;
    while ((c = fgetc(f)) != EOF) {
        if (n + 2 > *cap) { *cap = *cap * 2 + 128; *l = realloc(*l, *cap); if (!*l) exit(2); }
        if (c == '\n') break;
        (*l)[n++] = c;
    }
    if (c == EOF && !n) return 0;
    if (n + 2 > *cap) { *cap = n + 2; *l = realloc(*l, *cap); }
    (*l)[n] = 0;
    return 1;
}
static FILE *ouvre(const char *nom)
{
    if (!nom || !strcmp(nom, "-")) return stdin;
    FILE *f = fopen(nom, "r");
    if (!f) echec(nom);
    return f;
}
static void ferme(FILE *f) { if (f && f != stdin) fclose(f); }
struct lignes { char **v; int n, cap; };
static void lit_tout(struct lignes *t, int ac, char **av, int i)
{
    char *l = NULL; size_t cap = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (t->n == t->cap) { t->cap = t->cap * 2 + 64; t->v = realloc(t->v, t->cap * sizeof *t->v); if (!t->v) exit(2); }
            t->v[t->n++] = strdup(l);
        }
        ferme(f);
    } while (++i < ac);
}

/* ---------- sort, uniq, comm ---------- */
static int tri_n, tri_r, tri_f, tri_b, tri_champ, tri_sep;
static const char *cle(const char *s)
{
    for (int k = 1; k < tri_champ && *s; k++) {
        if (tri_sep) { while (*s && *s != tri_sep) s++; if (*s) s++; }
        else { while (isspace(*s)) s++; while (*s && !isspace(*s)) s++; }
    }
    if (tri_b || tri_n || tri_champ) while (*s == ' ' || *s == '\t') s++;
    return s;
}
static int compare_cles(const char *a, const char *b)
{
    const char *x = cle(a), *y = cle(b);
    if (tri_n) { long u = strtol(x, 0, 10), v = strtol(y, 0, 10); return u < v ? -1 : u > v; }
    if (tri_f) return strcasecmp(x, y);
    return strcmp(x, y);
}
static int compare_tri(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int r = compare_cles(x, y);
    if (!r) r = strcmp(x, y);
    return tri_r ? -r : r;
}
static int fait_sort(int ac, char **av)
{
    int unique = 0, i = 1; const char *sortie = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'n') tri_n = 1; else if (*p == 'r') tri_r = 1; else if (*p == 'f') tri_f = 1; else if (*p == 'b') tri_b = 1; else if (*p == 'u') unique = 1;
            else if (*p == 'k' || *p == 't' || *p == 'o') {
                const char *v = p[1] ? p + 1 : ++i < ac ? av[i] : "";
                if (*p == 'k') tri_champ = atoi(v); else if (*p == 't') tri_sep = *v; else sortie = v;
                break;
            } else { dprintf(2, "sort: -%c non pris en charge\n", *p); return 2; }
        }
    }
    struct lignes t = { 0 };
    lit_tout(&t, ac, av, i);
    qsort(t.v, t.n, sizeof *t.v, compare_tri);
    FILE *s = sortie ? fopen(sortie, "w") : stdout;
    if (!s) { echec(sortie); return 2; }
    for (int k = 0; k < t.n; k++) if (!unique || !k || compare_cles(t.v[k - 1], t.v[k])) { fputs(t.v[k], s); fputc('\n', s); }
    fflush(s);
    return erreur;
}
static int fait_uniq(int ac, char **av)
{
    int c = 0, d = 0, u = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) for (char *p = av[i] + 1; *p; p++) c |= *p == 'c', d |= *p == 'd', u |= *p == 'u';
    FILE *f = ouvre(i < ac ? av[i] : NULL), *s = i + 1 < ac ? fopen(av[i + 1], "w") : stdout;
    if (!f || !s) return 1;
    char *l = NULL, *avant = NULL; size_t cap = 0; int nb = 0;
    for (;;) {
        int encore = ligne_de(f, &l, &cap);
        if (encore && avant && !strcmp(l, avant)) { nb++; continue; }
        if (avant && !(d && nb < 2) && !(u && nb > 1)) { if (c) fprintf(s, "%7d ", nb); fputs(avant, s); fputc('\n', s); }
        if (!encore) break;
        free(avant); avant = strdup(l); nb = 1;
    }
    fflush(s);
    return 0;
}

/* ---------- cut, tr, tail, nl ---------- */
static int dans_liste(const char *l, long k)
{
    while (*l) {
        char *f; long a = *l == '-' ? 1 : strtol(l, &f, 10), b = a;
        if (*l != '-') l = f;
        if (*l == '-') { l++; b = isdigit(*l) ? strtol(l, &f, 10) : 0x7fffffff; if (isdigit(*l)) l = f; }
        if (k >= a && k <= b) return 1;
        if (*l == ',') l++; else break;
    }
    return 0;
}
static int fait_cut(int ac, char **av)
{
    const char *liste = NULL; int mode = 0, sep = '\t', s = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char o = av[i][1];
        if (o == 's') { s = 1; continue; }
        const char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        if (o == 'd') sep = *v; else if (o == 'f' || o == 'c' || o == 'b') mode = o, liste = v; else return 2;
    }
    if (!liste) { dprintf(2, "usage: cut -c liste | -f liste [-d c] [fichier...]\n"); return 2; }
    char *l = NULL; size_t cap = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (mode != 'f') { for (long k = 0; l[k]; k++) if (dans_liste(liste, k + 1)) putchar(l[k]); }
            else if (!strchr(l, sep)) { if (s) continue; fputs(l, stdout); }
            else {
                long k = 1; int deja = 0;
                for (char *p = l;; k++) {
                    char *q = strchr(p, sep);
                    if (dans_liste(liste, k)) { if (deja++) putchar(sep); for (char *x = p; *x && x != q; x++) putchar(*x); }
                    if (!q) break;
                    p = q + 1;
                }
            }
            putchar('\n');
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}
static int echappe_tr(const char **p)
{
    int c = (unsigned char)*(*p)++;
    if (c != '\\' || !**p) return c;
    c = (unsigned char)*(*p)++;
    return c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
}
static int ensemble_tr(const char *s, unsigned char *v, int max)
{
    int n = 0;
    while (*s && n < max) {
        if (s[0] == '[' && s[1] == ':') {
            const char *f = strstr(s + 2, ":]");
            if (f && f - s < 12) {
                char m[24]; snprintf(m, sizeof m, "[[:"); int k = 3;
                for (const char *x = s + 2; x < f; x++) m[k++] = *x;
                strcpy(m + k, ":]]");
                for (int c = 1; c < 256 && n < max; c++) { char t[2] = { c, 0 }; if (!fnmatch(m, t, 0)) v[n++] = c; }
                s = f + 2; continue;
            }
        }
        int a = echappe_tr(&s);
        if (*s == '-' && s[1]) { s++; int b = echappe_tr(&s); for (int c = a; c <= b && n < max; c++) v[n++] = c; }
        else v[n++] = a;
    }
    return n;
}
static int fait_tr(int ac, char **av)
{
    int d = 0, s = 0, c = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) for (char *p = av[i] + 1; *p; p++) d |= *p == 'd', s |= *p == 's', c |= *p == 'c' || *p == 'C';
    if (i >= ac) return 2;
    static unsigned char a[512], b[512]; int na = ensemble_tr(av[i], a, 512), nb = i + 1 < ac ? ensemble_tr(av[i + 1], b, 512) : 0;
    unsigned char ens[256] = { 0 }, serre[256] = { 0 }; int table[256];
    for (int k = 0; k < na; k++) ens[a[k]] = 1;
    if (c) for (int k = 0; k < 256; k++) ens[k] = !ens[k];
    for (int k = 0; k < 256; k++) table[k] = k;
    if (!d && nb) {
        if (c) { for (int k = 0; k < 256; k++) if (ens[k]) table[k] = b[nb - 1]; }
        else for (int k = 0; k < na; k++) table[a[k]] = b[k < nb ? k : nb - 1];
    }
    if (s) { if (d || nb) for (int k = 0; k < nb; k++) serre[b[k]] = 1; else memcpy(serre, ens, sizeof serre); }
    int x, dernier = -1;
    while ((x = getchar()) != EOF) {
        if (d && ens[x]) continue;
        if (!d) x = table[x];
        if (s && x == dernier && serre[x]) continue;
        putchar(x); dernier = x;
    }
    return 0;
}
static int fait_tail(int ac, char **av)
{
    long n = 10; int i = 1, octets = 0, depuis = 0;
    for (; i < ac && (av[i][0] == '-' || av[i][0] == '+') && av[i][1]; i++) {
        const char *v = av[i];
        if (v[0] == '-' && (v[1] == 'n' || v[1] == 'c')) { octets = v[1] == 'c'; v = v[2] ? v + 2 : ++i < ac ? av[i] : "10"; }
        depuis = *v == '+';
        if (*v == '+' || *v == '-') v++;
        n = strtol(v, 0, 10);
    }
    struct tas { char *s; size_t n, cap; } t = { 0 };
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (t.n == t.cap) { t.cap = t.cap * 2 + 4096; t.s = realloc(t.s, t.cap); if (!t.s) return 1; }
        t.s[t.n++] = c;
    }
    size_t debut = 0;
    if (octets) debut = depuis ? (n > 0 ? n - 1 : 0) : t.n > (size_t)n ? t.n - n : 0;
    else if (depuis) { for (long k = 1; k < n && debut < t.n; debut++) if (t.s[debut] == '\n') k++; }
    else { debut = t.n; long k = 0; while (debut) { if (t.s[debut - 1] == '\n' && debut != t.n && ++k == n) break; debut--; } if (!n) debut = t.n; }
    if (debut < t.n) fwrite(t.s + debut, 1, t.n - debut, stdout);
    return 0;
}
static int fait_nl(int ac, char **av)
{
    FILE *f = ouvre(ac > 1 ? av[1] : NULL);
    char *l = NULL; size_t cap = 0; int n = 0;
    while (f && ligne_de(f, &l, &cap)) if (*l) printf("%6d\t%s\n", ++n, l); else printf("\n");
    return !f;
}

/* ---------- grep et sed ---------- */
static int fait_grep(int ac, char **av)
{
    int drapeaux = 0, v = 0, c = 0, n = 0, q = 0, liste = 0, fixe = 0, x = 0, i = 1; const char *motif = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'i') drapeaux |= REG_ICASE; else if (*p == 'E') drapeaux |= REG_EXTENDED; else if (*p == 'F') fixe = 1;
            else if (*p == 'v') v = 1; else if (*p == 'c') c = 1; else if (*p == 'n') n = 1; else if (*p == 'q') q = 1; else if (*p == 'l') liste = 1; else if (*p == 'x') x = 1;
            else if (*p == 'e') { motif = p[1] ? p + 1 : ++i < ac ? av[i] : ""; break; }
            else { dprintf(2, "grep: -%c non pris en charge\n", *p); return 2; }
        }
    }
    if (!motif) { if (i >= ac) { dprintf(2, "usage: grep [-EFivcnqlx] motif [fichier...]\n"); return 2; } motif = av[i++]; }
    regex_t r;
    if (!fixe && regcomp(&r, motif, drapeaux)) { dprintf(2, "grep: motif incorrect\n"); return 2; }
    char *l = NULL; size_t cap = 0; int trouve = 0, plusieurs = ac - i > 1;
    do {
        const char *nom = i < ac ? av[i] : NULL;
        FILE *f = ouvre(nom);
        long num = 0, nb = 0;
        while (f && ligne_de(f, &l, &cap)) {
            num++;
            int ok;
            if (fixe) ok = x ? !strcmp(l, motif) : strstr(l, motif) != NULL;
            else { regmatch_t m; ok = !regexec(&r, l, 1, &m, 0) && (!x || (m.rm_so == 0 && !l[m.rm_eo])); }
            if (ok == v) continue;
            trouve = 1; nb++;
            if (q) return 0;
            if (liste) { puts(nom ? nom : "(entree)"); break; }
            if (c) continue;
            if (plusieurs) printf("%s:", nom);
            if (n) printf("%ld:", num);
            puts(l);
        }
        if (f && c && !liste) { if (plusieurs) printf("%s:", nom); printf("%ld\n", nb); }
        ferme(f);
    } while (++i < ac);
    return erreur ? 2 : !trouve;
}
/* sed : adresses (numero, $, /motif/, intervalle, !) et commandes s d p q = y a i c n */
struct adresse { int genre; long n; regex_t r; };              /* 0 aucune, 1 ligne, 2 derniere, 3 motif */
struct ordre { struct adresse a, b; int nie, actif, commande, global, imprime, quel; regex_t r; char *texte; };
static const char *lit_partie(const char *p, char sep, char *d, int max, int remplacement)
{
    int n = 0;
    while (*p && *p != sep && n < max - 2) {
        if (*p == '\\' && p[1]) {
            if (p[1] == sep) { d[n++] = sep; p += 2; continue; }
            if (p[1] == 'n' && !remplacement) { d[n++] = '\n'; p += 2; continue; }
            d[n++] = *p++;
        }
        d[n++] = *p++;
    }
    d[n] = 0;
    return *p == sep ? p + 1 : NULL;
}
static const char *lit_adresse(const char *p, struct adresse *a, int drapeaux)
{
    if (isdigit(*p)) { char *f; a->genre = 1; a->n = strtol(p, &f, 10); return f; }
    if (*p == '$') { a->genre = 2; return p + 1; }
    if (*p == '/') {
        char m[256]; p = lit_partie(p + 1, '/', m, sizeof m, 0);
        if (!p || regcomp(&a->r, m, drapeaux)) return NULL;
        a->genre = 3;
    }
    return p;
}
static int correspond(struct adresse *a, const char *l, long n, int dernier)
{
    regmatch_t m;
    return a->genre == 1 ? n == a->n : a->genre == 2 ? dernier : a->genre == 3 ? !regexec(&a->r, l, 1, &m, 0) : 1;
}
static void ajoute_c(char **d, size_t *n, size_t *cap, const char *s, size_t l)
{
    if (*n + l + 1 > *cap) { *cap = (*n + l) * 2 + 64; *d = realloc(*d, *cap); if (!*d) exit(2); }
    memcpy(*d + *n, s, l); *n += l; (*d)[*n] = 0;
}
static int substitue(struct ordre *o, char **ligne, size_t *cap)
{
    char *s = *ligne, *d = NULL; size_t n = 0, c = 0; regmatch_t m[10]; int vu = 0, fait = 0, eflags = 0;
    ajoute_c(&d, &n, &c, "", 0);
    char *p = s;
    while (!regexec(&o->r, p, 10, m, eflags)) {
        vu++;
        int remplace = o->global ? vu >= o->quel : vu == o->quel;
        ajoute_c(&d, &n, &c, p, m[0].rm_so);
        if (remplace) {
            fait = 1;
            for (const char *t = o->texte; *t; t++) {
                int g = -1;
                if (*t == '&') g = 0;
                else if (*t == '\\' && t[1] >= '0' && t[1] <= '9') g = *++t - '0';
                else if (*t == '\\' && t[1]) { t++; char x = *t == 'n' ? '\n' : *t == 't' ? '\t' : *t; ajoute_c(&d, &n, &c, &x, 1); continue; }
                if (g < 0) ajoute_c(&d, &n, &c, t, 1); else if (m[g].rm_so >= 0) ajoute_c(&d, &n, &c, p + m[g].rm_so, m[g].rm_eo - m[g].rm_so);
            }
        } else ajoute_c(&d, &n, &c, p + m[0].rm_so, m[0].rm_eo - m[0].rm_so);
        if (m[0].rm_eo == m[0].rm_so) { if (!p[m[0].rm_eo]) { p += m[0].rm_eo; break; } ajoute_c(&d, &n, &c, p + m[0].rm_eo, 1); p += m[0].rm_eo + 1; }
        else p += m[0].rm_eo;
        eflags = REG_NOTBOL;
        if (remplace && !o->global) break;
        if (!*p) break;
    }
    ajoute_c(&d, &n, &c, p, strlen(p));
    free(s); *ligne = d; *cap = c;
    return fait;
}
static int fait_sed(int ac, char **av)
{
    static struct ordre ordres[64]; int no = 0, muet = 0, drapeaux = 0, i = 1; static char script[4096];
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "-n")) muet = 1;
        else if (!strcmp(av[i], "-E") || !strcmp(av[i], "-r")) drapeaux = REG_EXTENDED;
        else if (!strcmp(av[i], "-e") && i + 1 < ac) { strcat(script, av[++i]); strcat(script, "\n"); }
        else { dprintf(2, "sed: option non prise en charge\n"); return 2; }
    }
    if (!*script) { if (i >= ac) { dprintf(2, "usage: sed [-nE] script [fichier...]\n"); return 2; } snprintf(script, sizeof script, "%s\n", av[i++]); }
    for (const char *p = script; *p && no < 64;) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == ';') p++;
        if (!*p) break;
        struct ordre *o = &ordres[no];
        if (!(p = lit_adresse(p, &o->a, drapeaux))) goto faux;
        if (*p == ',') { if (!(p = lit_adresse(p + 1, &o->b, drapeaux))) goto faux; }
        while (*p == ' ') p++;
        if (*p == '!') { o->nie = 1; p++; while (*p == ' ') p++; }
        o->commande = *p ? *p++ : 0; o->quel = 1;
        if (o->commande == 's' || o->commande == 'y') {
            char sep = *p++, m[512], r[512];
            if (!sep || !(p = lit_partie(p, sep, m, sizeof m, o->commande == 'y')) || !(p = lit_partie(p, sep, r, sizeof r, 1))) goto faux;
            o->texte = strdup(r);
            if (o->commande == 'y') { if (strlen(m) != strlen(r)) goto faux; struct ordre *x = o; x->r.__noeuds = strdup(m); }
            else {
                int d = drapeaux;
                for (; *p && *p != ';' && *p != '\n' && *p != ' '; p++) {
                    if (*p == 'g') o->global = 1; else if (*p == 'p') o->imprime = 1; else if (*p == 'i') d |= REG_ICASE;
                    else if (isdigit(*p)) { char *f; o->quel = strtol(p, &f, 10); p = f - 1; } else goto faux;
                }
                if (regcomp(&o->r, m, d)) goto faux;
            }
        } else if (o->commande && strchr("aic", o->commande)) {
            if (*p == '\\') p++;
            while (*p == ' ' || *p == '\n') p++;
            const char *f = strchr(p, '\n'); size_t l = f ? (size_t)(f - p) : strlen(p);
            o->texte = calloc(1, l + 1); memcpy(o->texte, p, l); p += l;
        } else if (!o->commande || !strchr("dpq=n", o->commande)) goto faux;
        no++;
    }
    char *l = NULL, *apres = NULL; size_t cap = 0, cap2 = 0; long n = 0;
    FILE *f = NULL; int encore = 0;
#define SUIVANTE(d, c) ({ int ok_ = 0; for (;;) { if (!f) { if (i > ac || (i == ac && n_fichiers)) break; f = ouvre(i < ac ? av[i] : NULL); i++; n_fichiers = 1; if (!f) continue; } if (ligne_de(f, d, c)) { ok_ = 1; break; } ferme(f); f = NULL; if (i >= ac) break; } ok_; })
    int n_fichiers = 0;
    encore = SUIVANTE(&apres, &cap2);
    while (encore) {
        { char *t = l; l = apres; apres = t; size_t c = cap; cap = cap2; cap2 = c; }
        encore = SUIVANTE(&apres, &cap2);
        n++;
        int efface = 0, fin = 0; const char *ajout = NULL;
        for (int k = 0; k < no && !efface && !fin; k++) {
            struct ordre *o = &ordres[k];
            int ok;
            if (!o->b.genre) ok = correspond(&o->a, l, n, !encore);
            else if (o->actif) { ok = 1; if (o->b.genre == 1 ? n >= o->b.n : correspond(&o->b, l, n, !encore)) o->actif = 0; }
            else { ok = correspond(&o->a, l, n, !encore); if (ok && !(o->b.genre == 1 && o->b.n <= n)) o->actif = 1; }
            if (ok == o->nie) continue;
            switch (o->commande) {
            case 's': if (substitue(o, &l, &cap) && o->imprime) puts(l); break;
            case 'y': for (char *p = l; *p; p++) { const char *q = strchr(o->r.__noeuds, *p); if (q) *p = o->texte[q - (char *)o->r.__noeuds]; } break;
            case 'd': efface = 1; break;
            case 'p': puts(l); break;
            case '=': printf("%ld\n", n); break;
            case 'q': fin = 1; break;
            case 'a': ajout = o->texte; break;
            case 'i': puts(o->texte); break;
            case 'c': efface = 1; if (!o->actif) puts(o->texte); break;
            case 'n':
                if (!encore) { fin = 1; break; }
                if (!muet) puts(l);
                { char *t = l; l = apres; apres = t; size_t c = cap; cap = cap2; cap2 = c; }
                encore = SUIVANTE(&apres, &cap2);
                n++;
                break;
            }
        }
        if (!efface && !muet) puts(l);
        if (ajout) puts(ajout);
        if (fin) break;
    }
    return erreur;
faux:
    dprintf(2, "sed: script incorrect\n");
    return 2;
}

/* ---------- expr ---------- */
static char **ex_v; static int ex_n, ex_i, ex_err;
static char *ex_nombre(long v) { char *s = malloc(24); snprintf(s, 24, "%ld", v); return s; }
static int ex_entier(const char *s, long *v) { char *f; *v = strtol(s, &f, 10); return *s && !*f; }
static int ex_vrai(const char *s) { long v; return *s && !(ex_entier(s, &v) && !v); }
static const char *ex_ou(int niveau);
static const char *ex_primaire(void)
{
    if (ex_i >= ex_n) { ex_err = 1; return "0"; }
    if (!strcmp(ex_v[ex_i], "(")) { ex_i++; const char *r = ex_ou(0); if (ex_i < ex_n && !strcmp(ex_v[ex_i], ")")) ex_i++; else ex_err = 1; return r; }
    return ex_v[ex_i++];
}
static const char *ex_motif(void)
{
    const char *a = ex_primaire();
    while (ex_i < ex_n && !strcmp(ex_v[ex_i], ":")) {
        ex_i++;
        const char *b = ex_primaire();
        regex_t r; regmatch_t m[2];
        if (regcomp(&r, b, 0)) { ex_err = 1; return "0"; }
        int ok = !regexec(&r, a, 2, m, 0) && m[0].rm_so == 0;
        if (r.re_nsub) {
            if (ok && m[1].rm_so >= 0) { char *s = calloc(1, m[1].rm_eo - m[1].rm_so + 1); memcpy(s, a + m[1].rm_so, m[1].rm_eo - m[1].rm_so); a = s; } else a = "";
        } else a = ex_nombre(ok ? m[0].rm_eo : 0);
    }
    return a;
}
static const char *ex_ou(int niveau)
{
    static const char *const ops[5][7] = { { "|" }, { "&" }, { "=", "!=", "<", "<=", ">", ">=" }, { "+", "-" }, { "*", "/", "%" } };
    if (niveau == 5) return ex_motif();
    const char *a = ex_ou(niveau + 1);
    while (ex_i < ex_n) {
        int k = 0;
        while (ops[niveau][k] && strcmp(ex_v[ex_i], ops[niveau][k])) k++;
        if (!ops[niveau][k]) break;
        ex_i++;
        const char *b = ex_ou(niveau + 1), *o = ops[niveau][k];
        long x, y;
        if (niveau == 0) a = ex_vrai(a) ? a : ex_vrai(b) ? b : "0";
        else if (niveau == 1) a = ex_vrai(a) && ex_vrai(b) ? a : "0";
        else if (niveau == 2) {
            int c = ex_entier(a, &x) && ex_entier(b, &y) ? (x > y) - (x < y) : strcmp(a, b);
            int r = o[0] == '=' ? !c : o[0] == '!' ? c != 0 : o[0] == '<' ? (o[1] ? c <= 0 : c < 0) : (o[1] ? c >= 0 : c > 0);
            a = r ? "1" : "0";
        } else if (!ex_entier(a, &x) || !ex_entier(b, &y) || ((*o == '/' || *o == '%') && !y)) { ex_err = 1; a = "0"; }
        else a = ex_nombre(*o == '+' ? x + y : *o == '-' ? x - y : *o == '*' ? x * y : *o == '/' ? x / y : x % y);
    }
    return a;
}
static int fait_expr(int ac, char **av)
{
    ex_v = av + 1; ex_n = ac - 1;
    const char *r = ex_ou(0);
    if (ex_err || ex_i != ex_n) { dprintf(2, "expr: expression incorrecte\n"); return 2; }
    puts(r);
    return !ex_vrai(r);
}

/* ---------- arbres de fichiers : find, du ---------- */
/* parcours de find et du : 0 = liens non suivis (defaut, -P), 1 = -H, 2 = -L */
static int parc_suivre;
static struct { unsigned long dev, ino; } parc_pile[64];
static int parc_etat(const char *chemin, int niveau, struct stat *s)
{
    if ((parc_suivre == 2 || (parc_suivre == 1 && !niveau)) && !stat(chemin, s)) return 0;
    return lstat(chemin, s);
}
/* un lien suivi peut remonter vers un ancetre : ne pas tourner en rond */
static int parc_entre(const char *chemin, int niveau, const struct stat *s)
{
    if (niveau >= 64) return 0;
    for (int i = 0; i < niveau; i++)
        if (parc_pile[i].dev == s->st_dev && parc_pile[i].ino == s->st_ino) { dprintf(2, "%s: boucle de liens symboliques\n", chemin); erreur = 1; return 0; }
    parc_pile[niveau].dev = s->st_dev; parc_pile[niveau].ino = s->st_ino;
    return 1;
}
static void find_dans(const char *chemin, const char *nom, int type, char **exec, int nexec, int niveau)
{
    struct stat s;
    if (parc_etat(chemin, niveau, &s)) { echec(chemin); return; }
    const char *base = strrchr(chemin, '/'); base = base && base[1] ? base + 1 : chemin;
    if ((!nom || !fnmatch(nom, base, 0)) && (!type || (type == 'f' ? S_ISREG(s.st_mode) : type == 'd' ? S_ISDIR(s.st_mode) : type == 'p' ? S_ISFIFO(s.st_mode) : type == 'l' ? S_ISLNK(s.st_mode) : S_ISCHR(s.st_mode)))) {
        if (!exec) puts(chemin);
        else {
            char *v[32]; int k = 0;
            for (; k < nexec && k < 31; k++) v[k] = strcmp(exec[k], "{}") ? exec[k] : (char *)chemin;
            v[k] = 0;
            fflush(stdout);
            if (!fork()) { execvp(v[0], v); echec(v[0]); _exit(127); }
            wait(0);
        }
    }
    if (!S_ISDIR(s.st_mode) || !parc_entre(chemin, niveau, &s)) return;
    DIR *d = opendir(chemin);
    if (!d) { echec(chemin); return; }
    struct lignes t = { 0 }; struct dirent *e;
    while ((e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
        char p[PATH_MAX];
        snprintf(p, sizeof p, "%s%s%s", chemin, chemin[strlen(chemin) - 1] == '/' ? "" : "/", e->d_name);
        if (t.n == t.cap) { t.cap = t.cap * 2 + 16; t.v = realloc(t.v, t.cap * sizeof *t.v); }
        t.v[t.n++] = strdup(p);
    }
    closedir(d);
    for (int i = 0; i < t.n; i++) { find_dans(t.v[i], nom, type, exec, nexec, niveau + 1); free(t.v[i]); }
    free(t.v);
}
static int fait_find(int ac, char **av)
{
    int i = 1, debut = 1, type = 0, nexec = 0; const char *nom = NULL; char **exec = NULL;
    for (; i < ac && (!strcmp(av[i], "-H") || !strcmp(av[i], "-L") || !strcmp(av[i], "-P")); i++)
        parc_suivre = av[i][1] == 'H' ? 1 : av[i][1] == 'L' ? 2 : 0;
    debut = i;
    while (i < ac && av[i][0] != '-') i++;
    int fin = i;
    for (; i < ac; i++) {
        if (!strcmp(av[i], "-name") && i + 1 < ac) nom = av[++i];
        else if (!strcmp(av[i], "-type") && i + 1 < ac) type = av[++i][0];
        else if (!strcmp(av[i], "-print")) { }
        else if (!strcmp(av[i], "-exec")) { exec = av + ++i; while (i < ac && strcmp(av[i], ";")) i++, nexec++; }
        else { dprintf(2, "find: %s non pris en charge\n", av[i]); return 2; }
    }
    if (fin == debut) find_dans(".", nom, type, exec, nexec, 0);
    for (int k = debut; k < fin; k++) find_dans(av[k], nom, type, exec, nexec, 0);
    return erreur;
}
static long du_de(const char *chemin, int resume, int niveau)
{
    struct stat s;
    if (parc_etat(chemin, niveau, &s)) { echec(chemin); return 0; }
    long blocs = (s.st_size + 511) / 512;
    if (S_ISDIR(s.st_mode) && parc_entre(chemin, niveau, &s)) {
        DIR *d = opendir(chemin); struct dirent *e;
        while (d && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
            char p[PATH_MAX]; snprintf(p, sizeof p, "%s/%s", chemin, e->d_name);
            blocs += du_de(p, resume, niveau + 1);
        }
        if (d) closedir(d);
    }
    if (!niveau || (!resume && S_ISDIR(s.st_mode))) printf("%ld\t%s\n", blocs, chemin);
    return blocs;
}

/* ---------- divers ---------- */
static int fait_xargs(int ac, char **av)
{
    int max = 1000, i = 1;
    if (ac > 2 && !strcmp(av[1], "-n")) max = atoi(av[2]), i = 3;
    static char *v[1024]; static char mot[4096]; int base = 0, rendu = 0;
    if (i == ac) v[base++] = "echo"; else for (; i < ac; i++) v[base++] = av[i];
    int c = getchar(), k = base, fait = 0;
    while (c != EOF) {
        while (c != EOF && isspace(c)) c = getchar();
        if (c == EOF) break;
        int n = 0, q = 0;
        for (; c != EOF && (q || !isspace(c)); c = getchar()) {
            if (q) { if (c == q) { q = 0; continue; } }
            else if (c == '\'' || c == '"') { q = c; continue; }
            else if (c == '\\') { if ((c = getchar()) == EOF) break; }
            if (n < (int)sizeof mot - 1) mot[n++] = c;
        }
        mot[n] = 0; v[k++] = strdup(mot);
        if (k - base >= max || k >= 1023) {
            v[k] = 0;
            if (!fork()) { execvp(v[0], v); echec(v[0]); _exit(127); }
            int st; wait(&st); if (st) rendu = 123;
            k = base; fait = 1;
        }
    }
    if (k > base || !fait) {
        v[k] = 0;
        if (!fork()) { execvp(v[0], v); echec(v[0]); _exit(127); }
        int st; wait(&st); if (st) rendu = 123;
    }
    return rendu;
}
static int fait_cmp(int ac, char **av)
{
    int s = ac > 1 && !strcmp(av[1], "-s"), i = 1 + s;
    if (ac - i < 2) return 2;
    FILE *a = ouvre(av[i]), *b = ouvre(av[i + 1]);
    if (!a || !b) return 2;
    long n = 1, l = 1;
    for (;; n++) {
        int x = fgetc(a), y = fgetc(b);
        if (x != y) {
            if (!s) { if (x == EOF || y == EOF) dprintf(2, "cmp: fin de %s atteinte\n", av[i + (y == EOF)]); else printf("%s %s differ: char %ld, line %ld\n", av[i], av[i + 1], n, l); }
            return 1;
        }
        if (x == EOF) return 0;
        if (x == '\n') l++;
    }
}
static int fait_od(int ac, char **av)
{
    int i = 1, c = 0, x = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) { c |= !!strchr(av[i], 'c'); x |= !!strchr(av[i], 'x'); }
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    unsigned char b[16]; size_t n; long pos = 0;
    while ((n = fread(b, 1, 16, f)) > 0) {
        printf("%07lo", pos);
        for (size_t k = 0; k < n; k++) {
            if (c && b[k] >= 32 && b[k] < 127) printf("   %c", b[k]);
            else if (c && (b[k] == '\n' || b[k] == '\t' || !b[k])) printf("  \\%c", b[k] == '\n' ? 'n' : b[k] == '\t' ? 't' : '0');
            else if (x) printf(" %02x", b[k]);
            else printf(" %03o", b[k]);
        }
        printf("\n"); pos += n;
    }
    printf("%07lo\n", pos);
    return 0;
}
static int fait_date(int ac, char **av)
{
    time_t t = time(0); char b[256]; int u = ac > 1 && !strcmp(av[1], "-u"), i = 1 + u;
    struct tm *m = u ? gmtime(&t) : localtime(&t);
    const char *f = i < ac && av[i][0] == '+' ? av[i] + 1 : "%a %b %d %H:%M:%S %Z %Y";
    b[0] = 0;
    if (!strftime(b, sizeof b, f, m) && *f) return 1;
    puts(b);
    return 0;
}
#include "outils2.h"
#include "fichiers.h"
#include "outils3.h"
#include "../printf.h"
#include "terminal.h"
#include "outils4.h"
#include "ed.h"
#include "pax.h"
#include "bc.h"
#include "outils5.h"
#include "systeme.h"
#include "issue8.h"
static int fait_outil(const char *c, int ac, char **av)
{
#define EST_(x) (!strcmp(c, x))
    if (EST_("file")) return fait_file(ac, av);
    if (EST_("pathchk")) return fait_pathchk(ac, av);
    if (EST_("getconf")) return fait_getconf(ac, av);
    if (EST_("time")) return fait_time(ac, av);
    if (EST_("uuencode")) return fait_uuencode(ac, av);
    if (EST_("uudecode")) return fait_uudecode(ac, av);
    if (EST_("strings")) return fait_strings(ac, av);
    if (EST_("tsort")) return fait_tsort(ac, av);
    if (EST_("expand")) return fait_expand(ac, av, 0);
    if (EST_("unexpand")) return fait_expand(ac, av, 1);
    if (EST_("asa")) return fait_asa(ac, av);
    if (EST_("logger")) return fait_logger(ac, av);
    if (EST_("locale")) return fait_locale(ac, av);
    if (EST_("mesg")) return fait_mesg(ac, av);
    if (EST_("kill")) return fait_kill(ac, av);
    if (EST_("printf")) return fmt_printf(ac, av);
    if (EST_("pr")) return fait_pr(ac, av);
    if (EST_("ed")) return fait_ed(ac, av);
    if (EST_("tput")) return fait_tput(ac, av);
    if (EST_("tabs")) return fait_tabs(ac, av);
    if (EST_("tic")) return fait_tic(ac, av);
    if (EST_("infocmp")) return fait_infocmp(ac, av);
    if (EST_("untic")) return fait_untic(ac, av);
    if (EST_("pax")) return fait_pax(ac, av);
    if (EST_("bc")) return fait_bc(ac, av);
    if (EST_("link")) return fait_link(ac, av);
    if (EST_("df")) return fait_df(ac, av);
    if (EST_("id")) return fait_id(ac, av);
    if (EST_("nice")) return fait_nice(ac, av);
    if (EST_("renice")) return fait_renice(ac, av);
    if (EST_("fuser")) return fait_fuser(ac, av);
    if (EST_("unlink")) return fait_unlink(ac, av);
    if (EST_("what")) return fait_what(ac, av);
    if (EST_("csplit")) return fait_csplit(ac, av);
    if (EST_("compress")) return fait_compress(ac, av, 0);
    if (EST_("uncompress")) return fait_compress(ac, av, 1);
    if (EST_("zcat")) return fait_compress(ac, av, 2);
    if (EST_("sort")) return fait_sort(ac, av);
    if (EST_("uniq")) return fait_uniq(ac, av);
    if (EST_("cut")) return fait_cut(ac, av);
    if (EST_("tr")) return fait_tr(ac, av);
    if (EST_("tail")) return fait_tail(ac, av);
    if (EST_("nl")) return fait_nl(ac, av);
    if (EST_("grep")) return fait_grep(ac, av);
    if (EST_("sed")) return fait_sed(ac, av);
    if (EST_("expr")) return fait_expr(ac, av);
    if (EST_("find")) return fait_find(ac, av);
    if (EST_("xargs")) return fait_xargs(ac, av);
    if (EST_("cmp")) return fait_cmp(ac, av);
    if (EST_("od")) return fait_od(ac, av);
    if (EST_("date")) return fait_date(ac, av);
    if (EST_("mkdir")) return fait_mkdir(ac, av);
    if (EST_("ln")) return fait_ln(ac, av);
    if (EST_("readlink")) return fait_readlink(ac, av);
    if (EST_("realpath")) return fait_realpath(ac, av);
    if (EST_("timeout")) return fait_timeout(ac, av);
    if (EST_("gettext")) return fait_gettext(ac, av, 0);
    if (EST_("ngettext")) return fait_gettext(ac, av, 1);
    if (EST_("msgfmt")) return fait_msgfmt(ac, av);
    if (EST_("xgettext")) return fait_xgettext(ac, av);
    if (EST_("du")) {
        int r = 0, i = 1;
        for (; i < ac && av[i][0] == '-' && av[i][1]; i++)
            for (char *o = av[i] + 1; *o; o++) {
                if (*o == 's') r = 1; else if (*o == 'H') parc_suivre = 1; else if (*o == 'L') parc_suivre = 2;
                else return usage("du [-s] [-H|-L] [fichier...]");
            }
        if (i == ac) du_de(".", r, 0);
        for (; i < ac; i++) du_de(av[i], r, 0);
        return erreur;
    }
    if (EST_("tee")) {
        int a = ac > 1 && !strcmp(av[1], "-a"), n = 0, f[16];
        for (int i = 1 + a; i < ac && n < 16; i++) { f[n] = open(av[i], O_WRONLY | O_CREAT | (a ? O_APPEND : O_TRUNC), 0666); if (f[n] < 0) echec(av[i]); else n++; }
        char b[1024]; ssize_t r;
        while ((r = read(0, b, sizeof b)) > 0) { write(1, b, r); for (int i = 0; i < n; i++) write(f[i], b, r); }
        return erreur;
    }
    if (EST_("seq")) {
        long a = ac > 2 ? atol(av[1]) : 1, p = ac > 3 ? atol(av[2]) : 1, z = ac > 1 ? atol(av[ac - 1]) : 0;
        if (ac < 2 || !p) return 2;
        for (long k = a; p > 0 ? k <= z : k >= z; k += p) printf("%ld\n", k);
        return 0;
    }
    if (EST_("basename") && ac > 1) {
        char *p = av[1]; size_t n = strlen(p);
        while (n > 1 && p[n - 1] == '/') p[--n] = 0;
        char *b = strrchr(p, '/'); b = b && b[1] ? b + 1 : p;
        size_t l = strlen(b), s = ac > 2 ? strlen(av[2]) : 0;
        if (s && s < l && !strcmp(b + l - s, av[2])) b[l - s] = 0;
        puts(b);
        return 0;
    }
    if (EST_("dirname") && ac > 1) {
        char *p = av[1]; size_t n = strlen(p);
        while (n > 1 && p[n - 1] == '/') p[--n] = 0;
        char *b = strrchr(p, '/');
        if (!b) { puts("."); return 0; }
        while (b > p && *b == '/') b--;
        b[1] = 0; puts(p);
        return 0;
    }
    if (EST_("yes")) { for (;;) if (puts(ac > 1 ? av[1] : "y") == EOF || ferror(stdout)) return 1; }
    if (EST_("which")) {
        int r = 0;
        for (int i = 1; i < ac; i++) { char p[PATH_MAX]; snprintf(p, sizeof p, "/bin/%s", av[i]); if (!access(p, X_OK)) puts(p); else r = 1; }
        return r;
    }
    if (EST_("chgrp")) return fait_chgrp(ac, av);
    if (EST_("comm")) return fait_comm(ac, av);
    if (EST_("join")) return fait_join(ac, av);
    if (EST_("paste")) return fait_paste(ac, av);
    if (EST_("split")) return fait_split(ac, av);
    if (EST_("tty")) return fait_tty(ac, av);
    if (EST_("cksum")) return fait_cksum(ac, av);
    if (EST_("dd")) return fait_dd(ac, av);
    if (EST_("diff")) return fait_diff(ac, av);
    if (EST_("ps")) return fait_ps(ac, av);
    if (EST_("ls")) return fait_ls(ac, av);
    if (EST_("cp")) return fait_cp(ac, av);
    if (EST_("rm")) return fait_rm(ac, av);
    if (EST_("mv")) return fait_mv(ac, av);
    if (EST_("fold")) return fait_fold(ac, av);
    if (EST_("cal")) return fait_cal(ac, av);
    if (EST_("nohup")) return fait_nohup(ac, av);
    if (EST_("more")) return fait_more(ac, av);
    if (EST_("stty")) return fait_stty(ac, av);
    if (EST_("logname")) return fait_logname();
    if (EST_("sync")) { sync(); return 0; }
    if (EST_("chown") && ac > 2) {
        int h = !strcmp(av[1], "-h");
        if (h) av++, ac--;
        if (ac < 3) return usage("chown [-h] proprietaire[:groupe] fichier...");
        char *g = strchr(av[1], ':'); if (g) *g++ = 0;
        struct passwd *pw = getpwnam(av[1]); uid_t u = pw ? pw->pw_uid : (uid_t)atoi(av[1]);
        struct group *gr = g ? getgrnam(g) : 0; gid_t gid = !g ? (gid_t)-1 : gr ? gr->gr_gid : (gid_t)atoi(g);
        for (int i = 2; i < ac; i++) if (h ? lchown(av[i], u, gid) : chown(av[i], u, gid)) echec(av[i]);
        return erreur;
    }
    return -1;
}
