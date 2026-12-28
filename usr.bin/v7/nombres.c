/* factor primes sum size units dc */
#include "v7outils.h"

static int lit_u64(const char *s, unsigned long *v)
{
    char *fin;
    if (!isdigit((unsigned char)*s)) return -1;
    errno = 0;
    *v = strtoul(s, &fin, 10);
    return *fin || errno ? -1 : 0;
}
static int premier(unsigned long n)
{
    if (n < 4) return n > 1;
    if (!(n & 1) || !(n % 3)) return 0;
    for (unsigned long d = 5; d <= n / d; d += 6) if (!(n % d) || !(n % (d + 2))) return 0;
    return 1;
}
static void factorise(unsigned long n)
{
    printf("%lu:", n);
    while (n > 1 && !(n & 1)) printf(" 2"), n >>= 1;
    for (unsigned long d = 3; d <= n / d; d += 2) while (!(n % d)) printf(" %lu", d), n /= d;
    if (n > 1) printf(" %lu", n);
    putchar('\n');
}
/* nombres donnes en argument, ou lus un par ligne ; limite a 10^15 : au-dela l'essai des diviseurs est trop long */
COMMANDE(factor)
{
    char t[64];
    for (int i = 1; ; i++) {
        const char *s;
        if (ac > 1) { if (i >= ac) return 0; s = av[i]; }
        else { if (!fgets(t, sizeof t, stdin)) return 0; t[strcspn(t, "\n")] = 0; s = t; }
        unsigned long n;
        if (lit_u64(s, &n) || n > 1000000000000000UL) { dprintf(2, "factor: nombre refuse : %s (10^15 au plus)\n", s); return 1; }
        factorise(n);
    }
}
COMMANDE(primes)
{
    unsigned long de, a;
    if (ac < 2 || ac > 3 || lit_u64(av[1], &de) || (ac > 2 && lit_u64(av[2], &a))) { dprintf(2, "usage: primes debut [fin]\n"); return 2; }
    if (ac == 2) a = de + 1000;
    if (a > 1000000000000000UL) { dprintf(2, "primes: 10^15 au plus\n"); return 2; }
    for (unsigned long n = de; n <= a; n++) if (premier(n)) printf("%lu\n", n);
    return 0;
}

/* somme de controle a rotation de 16 bits, et blocs de 512 octets */
static unsigned somme_de(FILE *f, unsigned long *octets)
{
    unsigned s = 0;
    int c;
    for (*octets = 0; (c = getc(f)) != EOF; (*octets)++) s = ((s >> 1 | (s & 1) << 15) + c) & 0xFFFF;
    return s;
}
COMMANDE(sum)
{
    int rendu = 0;
    for (int i = 1; i == 1 || i < ac; i++) {
        FILE *f = ac > 1 ? fopen(av[i], "r") : stdin;
        if (!f) { perror(av[i]); rendu = 1; continue; }
        unsigned long o;
        unsigned s = somme_de(f, &o);
        printf("%05u %lu%s%s\n", s, (o + 511) / 512, ac > 1 ? " " : "", ac > 1 ? av[i] : "");
        if (f != stdin) fclose(f);
    }
    return rendu;
}

/* size : code, donnees et zone nulle d'un ELF 64 bits, d'apres ses sections */
struct elf_tete { unsigned char id[16]; u16 type, machine; u32 version; u64 entree, phoff, shoff; u32 drapeaux; u16 eh, phent, phnum, shent, shnum, shstr; };
struct elf_section { u32 nom, type; u64 drapeaux, adresse, decalage, taille; u32 lien, info; u64 alignement, entree; };
COMMANDE(size)
{
    int rendu = 0;
    if (ac < 2) { dprintf(2, "usage: size fichier...\n"); return 2; }
    printf("   text\t   data\t    bss\t    dec\tfichier\n");
    for (int i = 1; i < ac; i++) {
        FILE *f = fopen(av[i], "r");
        if (!f) { perror(av[i]); rendu = 1; continue; }
        struct elf_tete e;
        u64 t = 0, d = 0, b = 0;
        int bon = fread(&e, sizeof e, 1, f) == 1 && !memcmp(e.id, "\177ELF", 4) && e.id[4] == 2 && e.shent == sizeof(struct elf_section);
        for (int k = 0; bon && k < e.shnum; k++) {
            struct elf_section s;
            if (fseek(f, e.shoff + (long)k * sizeof s, SEEK_SET) || fread(&s, sizeof s, 1, f) != 1) { bon = 0; break; }
            if (!(s.drapeaux & 2)) continue;                     /* section non chargee */
            if (s.type == 8) b += s.taille; else if (s.drapeaux & 1) d += s.taille; else t += s.taille;
        }
        if (bon) printf("%7lu\t%7lu\t%7lu\t%7lu\t%s\n", t, d, b, t + d + b, av[i]);
        else dprintf(2, "size: %s : pas un ELF 64 bits lisible\n", av[i]), rendu = 1;
        fclose(f);
    }
    return rendu;
}

/* units : chaque unite vaut tant d'unites de base de sa grandeur */
static const struct unite { const char *nom; char grandeur; double vaut, decalage; } unites[] = {
    { "m", 'L', 1, 0 }, { "km", 'L', 1000, 0 }, { "cm", 'L', 0.01, 0 }, { "mm", 'L', 0.001, 0 },
    { "pouce", 'L', 0.0254, 0 }, { "pied", 'L', 0.3048, 0 }, { "yard", 'L', 0.9144, 0 }, { "mille", 'L', 1609.344, 0 },
    { "marin", 'L', 1852, 0 }, { "parsec", 'L', 3.0856775814913673e16, 0 }, { "annee-lumiere", 'L', 9.4607304725808e15, 0 },
    { "kg", 'M', 1, 0 }, { "g", 'M', 0.001, 0 }, { "tonne", 'M', 1000, 0 }, { "livre", 'M', 0.45359237, 0 }, { "once", 'M', 0.028349523125, 0 },
    { "s", 'T', 1, 0 }, { "min", 'T', 60, 0 }, { "h", 'T', 3600, 0 }, { "jour", 'T', 86400, 0 }, { "semaine", 'T', 604800, 0 }, { "an", 'T', 31557600, 0 },
    { "litre", 'V', 0.001, 0 }, { "m3", 'V', 1, 0 }, { "gallon", 'V', 0.003785411784, 0 }, { "pinte", 'V', 0.000473176473, 0 },
    { "m2", 'S', 1, 0 }, { "hectare", 'S', 10000, 0 }, { "acre", 'S', 4046.8564224, 0 },
    { "m/s", 'v', 1, 0 }, { "km/h", 'v', 1000.0 / 3600, 0 }, { "noeud", 'v', 1852.0 / 3600, 0 }, { "mph", 'v', 0.44704, 0 },
    { "octet", 'I', 1, 0 }, { "ko", 'I', 1000, 0 }, { "Mo", 'I', 1e6, 0 }, { "Go", 'I', 1e9, 0 }, { "Kio", 'I', 1024, 0 }, { "Mio", 'I', 1048576, 0 }, { "Gio", 'I', 1073741824, 0 },
    { "kelvin", 'K', 1, 0 }, { "celsius", 'K', 1, 273.15 }, { "fahrenheit", 'K', 5.0 / 9, 459.67 },
};
static const struct unite *unite(const char *n)
{
    for (size_t i = 0; i < sizeof unites / sizeof *unites; i++) if (!strcmp(n, unites[i].nom)) return &unites[i];
    return NULL;
}
COMMANDE(units)
{
    if (ac == 2 && !strcmp(av[1], "-l")) {
        for (size_t i = 0; i < sizeof unites / sizeof *unites; i++) puts(unites[i].nom);
        return 0;
    }
    char *fin = "x";
    double q = ac == 4 ? strtod(av[1], &fin) : 0;
    if (ac != 4 || *fin) { dprintf(2, "usage: units quantite de vers   |   units -l\n"); return 2; }
    const struct unite *d = unite(av[2]), *a = unite(av[3]);
    if (!d || !a) { dprintf(2, "units: unite inconnue : %s\n", d ? av[3] : av[2]); return 1; }
    if (d->grandeur != a->grandeur) { dprintf(2, "units: %s et %s ne mesurent pas la meme chose\n", av[2], av[3]); return 1; }
    printf("%.10g %s = %.10g %s\n", q, av[2], (q + d->decalage) * d->vaut / a->vaut - a->decalage, av[3]);
    return 0;
}

/* ---------- dc : calculatrice en notation polonaise inverse, precision illimitee ----------
   Un nombre est un entier MINT divise par 10^e. */
struct val { MINT *n; int e; char *texte; };              /* texte non NULL : une chaine entre crochets */
static struct val *pile;
static int hauteur, echelle;
static struct val registres[256];

static MINT *puissance10(int e)
{
    MINT *dix = itom(10), *r = itom(1);
    rpow(dix, e, r);
    mfree(dix);
    return r;
}
static void empile(struct val v)
{
    pile = plus(pile, (hauteur + 1) * sizeof *pile);
    pile[hauteur++] = v;
}
static struct val copie_val(struct val v)
{
    struct val c = { NULL, v.e, NULL };
    if (v.texte) c.texte = strdup(v.texte);
    else c.n = itom(0), mcopie(v.n, c.n);
    return c;
}
static void jette(struct val v) { if (v.n) mfree(v.n); free(v.texte); }
static int depile2(struct val *a, struct val *b)
{
    if (hauteur < 2 || pile[hauteur - 1].texte || pile[hauteur - 2].texte) { dprintf(2, "dc: il faut deux nombres\n"); return -1; }
    *b = pile[--hauteur]; *a = pile[--hauteur];
    return 0;
}
/* change le nombre de decimales, en tronquant */
static void ramene(struct val *v, int e)
{
    if (e == v->e) return;
    MINT *p = puissance10(e > v->e ? e - v->e : v->e - e);
    if (e > v->e) mult(v->n, p, v->n); else mdiv(v->n, p, v->n, NULL);
    v->e = e;
    mfree(p);
}
static void affiche(struct val v)
{
    if (v.texte) { puts(v.texte); return; }
    char *s = mtos(v.n), *c = s;
    if (*c == '-') putchar('-'), c++;
    int n = strlen(c);
    if (!v.e || !strcmp(c, "0")) puts(c);
    else if (n > v.e) printf("%.*s.%s\n", n - v.e, c, c + n - v.e);
    else { putchar('.'); for (int i = n; i < v.e; i++) putchar('0'); puts(c); }
    free(s);
}
static int evalue(const char *p, int profondeur);
static int calcul(int op)
{
    struct val a, b;
    if (depile2(&a, &b)) return 0;
    struct val r = { itom(0), 0, NULL };
    if ((op == '/' || op == '%') && !b.n->len) { dprintf(2, "dc: division par zero\n"); empile(a); empile(b); mfree(r.n); return 0; }
    if (op == '+' || op == '-') {
        r.e = a.e > b.e ? a.e : b.e;
        ramene(&a, r.e); ramene(&b, r.e);
        if (op == '+') madd(a.n, b.n, r.n); else msub(a.n, b.n, r.n);
    } else if (op == '*') {
        mult(a.n, b.n, r.n);
        r.e = a.e + b.e;
        int max = echelle > a.e ? echelle : a.e;
        if (b.e > max) max = b.e;
        if (r.e > max) ramene(&r, max);
    } else if (op == '/' || op == '%') {
        /* quotient a "echelle" decimales ; le reste est a - q * b */
        struct val x = copie_val(a);
        ramene(&x, echelle + b.e > a.e ? echelle + b.e : a.e);
        MINT *q = itom(0);
        mdiv(x.n, b.n, q, NULL);
        struct val qv = { q, x.e - b.e, NULL };
        ramene(&qv, echelle);
        if (op == '/') mcopie(qv.n, r.n), r.e = echelle;
        else {
            struct val pr = { itom(0), qv.e + b.e, NULL };
            mult(qv.n, b.n, pr.n);
            r.e = pr.e > a.e ? pr.e : a.e;
            ramene(&a, r.e); ramene(&pr, r.e);
            msub(a.n, pr.n, r.n);
            jette(pr);
        }
        mfree(qv.n);
        jette(x);
    } else {                                              /* puissance entiere positive */
        ramene(&b, 0);
        char *s = mtos(b.n);
        long n = atol(s);
        free(s);
        if (n < 0 || n > 100000) { dprintf(2, "dc: exposant de 0 a 100000\n"); empile(a); empile(b); mfree(r.n); return 0; }
        rpow(a.n, n, r.n);
        r.e = a.e * n;
        int max = echelle > a.e ? echelle : a.e;
        if (r.e > max) ramene(&r, max);
    }
    jette(a); jette(b);
    empile(r);
    return 0;
}
/* rend 1 pour quitter */
static int evalue(const char *p, int profondeur)
{
    if (profondeur > 2000) { dprintf(2, "dc: macros trop imbriquees\n"); return 0; }
    for (; *p; p++) {
        int c = (unsigned char)*p;
        if (isdigit(c) || c == '.' || c == '_') {
            int signe = c == '_';
            if (signe) p++;
            char *s = plus(NULL, strlen(p) + 2);
            int n = 0, e = 0, point = 0;
            if (signe) s[n++] = '-';
            for (; isdigit((unsigned char)*p) || (*p == '.' && !point); p++) {
                if (*p == '.') point = 1;
                else s[n++] = *p, e += point;
            }
            p--;
            if (n == signe) s[n++] = '0';
            s[n] = 0;
            empile((struct val){ stom(s), e, NULL });
            free(s);
        } else if (c == '[') {
            const char *d = ++p;
            for (int ouverts = 1; *p; p++) {
                if (*p == '[') ouverts++;
                else if (*p == ']' && !--ouverts) break;
            }
            empile((struct val){ NULL, 0, strndup(d, p - d) });
            if (!*p) break;
        } else if (strchr("+-*/%^", c)) calcul(c);
        else if (c == 'p') { if (hauteur) affiche(pile[hauteur - 1]); else dprintf(2, "dc: pile vide\n"); }
        else if (c == 'n') { if (hauteur) { struct val v = pile[--hauteur]; affiche(v); jette(v); } }
        else if (c == 'f') for (int i = hauteur - 1; i >= 0; i--) affiche(pile[i]);
        else if (c == 'c') { while (hauteur) jette(pile[--hauteur]); }
        else if (c == 'd') { if (hauteur) empile(copie_val(pile[hauteur - 1])); }
        else if (c == 'r') { if (hauteur > 1) { struct val t = pile[hauteur - 1]; pile[hauteur - 1] = pile[hauteur - 2]; pile[hauteur - 2] = t; } }
        else if (c == 'z') { int h = hauteur; empile((struct val){ itom(h), 0, NULL }); }
        else if (c == 'K') empile((struct val){ itom(echelle), 0, NULL });
        else if (c == 'v') {
            if (!hauteur || pile[hauteur - 1].texte || pile[hauteur - 1].n->signe) { dprintf(2, "dc: racine impossible\n"); continue; }
            struct val *v = &pile[hauteur - 1];
            int e = v->e > echelle ? v->e : echelle;
            ramene(v, 2 * e);
            msqrt(v->n, v->n, NULL);
            v->e = e;
        } else if (c == 'k') {
            if (!hauteur || pile[hauteur - 1].texte) continue;
            struct val v = pile[--hauteur];
            ramene(&v, 0);
            char *s = mtos(v.n);
            long n = atol(s);
            if (n >= 0 && n <= 10000) echelle = n; else dprintf(2, "dc: echelle de 0 a 10000\n");
            free(s); jette(v);
        } else if ((c == 's' || c == 'l') && p[1]) {
            int r = (unsigned char)*++p;
            if (c == 's') { if (hauteur) { jette(registres[r]); registres[r] = pile[--hauteur]; } }
            else if (registres[r].n || registres[r].texte) empile(copie_val(registres[r]));
            else empile((struct val){ itom(0), 0, NULL });
        } else if (c == 'x') {
            if (hauteur && pile[hauteur - 1].texte) {
                struct val v = pile[--hauteur];
                int fin = evalue(v.texte, profondeur + 1);
                jette(v);
                if (fin) return 1;
            }
        } else if ((c == '<' || c == '>' || c == '=' || c == '!') && p[1]) {
            int non = c == '!';
            if (non) c = (unsigned char)*++p;
            if (!c || !p[1]) continue;
            int r = (unsigned char)*++p;
            struct val a, b;
            if (depile2(&a, &b)) continue;
            int e = a.e > b.e ? a.e : b.e;
            ramene(&a, e); ramene(&b, e);
            int k = mcmp(b.n, a.n);                       /* le sommet compare au suivant */
            int vrai = (c == '<' ? k < 0 : c == '>' ? k > 0 : !k) ^ non;
            jette(a); jette(b);
            if (vrai && registres[r].texte) {
                char *t = strdup(registres[r].texte);
                int fin = evalue(t, profondeur + 1);
                free(t);
                if (fin) return 1;
            }
        } else if (c == 'q') return 1;
        else if (c == '#') { while (p[1] && p[1] != '\n') p++; }
        else if (!isspace(c)) dprintf(2, "dc: commande inconnue : %c\n", c);
    }
    return 0;
}
COMMANDE(dc)
{
    if (ac == 3 && !strcmp(av[1], "-e")) { evalue(av[2], 0); return 0; }
    FILE *f = ac > 1 ? fopen(av[1], "r") : stdin;
    if (!f) { perror(av[1]); return 1; }
    char *t = NULL;
    size_t n = 0;
    while (ligne(f, &t, &n)) { if (evalue(t, 0)) break; fflush(stdout); }
    return 0;
}
