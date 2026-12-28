/* la bibliotheque d'execution de f77 : entrees-sorties, formats et fonctions */
#include <libc.h>
#include <math.h>

static const char *fmt, *pf, *debut_groupe;
static int colonne_ecrite, repetition, reste;

void f77_commence(void) { setvbuf(stdout, NULL, _IOLBF, 0); }
void f77_arret(const char *m)
{
    if (m) dprintf(2, "STOP %s\n", m);
    fflush(stdout);
    exit(0);
}
static void faute(const char *m) { fflush(stdout); dprintf(2, "f77: %s\n", m); exit(2); }

/* ---------- ecriture ---------- */
static void met(const char *s) { fputs(s, stdout); colonne_ecrite += strlen(s); }
static void blancs(int n) { while (n-- > 0) putchar(' '), colonne_ecrite++; }
/* avance dans le format jusqu'au prochain descripteur de donnee, en ecrivant ce qui precede.
   Rend sa lettre, ou 0 a la fin du format. */
static int avance(int *largeur, int *decimales, int arret_fin)
{
    for (;;) {
        while (*pf == ' ' || *pf == ',') pf++;
        if (!*pf) return 0;
        if (*pf == ')') {
            if (debut_groupe && repetition > 1) { repetition--; pf = debut_groupe; continue; }
            if (debut_groupe) { debut_groupe = NULL; pf++; continue; }
            return 0;
        }
        if (*pf == '/') { pf++; putchar('\n'); colonne_ecrite = 0; continue; }
        if (*pf == '\'' || *pf == '"') {
            char q = *pf;
            for (pf++; *pf; pf++) {
                if (*pf == q) { if (pf[1] != q) { pf++; break; } pf++; }
                putchar(*pf); colonne_ecrite++;
            }
            continue;
        }
        int n = 0, a_n = 0;
        while (isdigit((unsigned char)*pf)) n = n * 10 + *pf++ - '0', a_n = 1;
        int c = tolower((unsigned char)*pf);
        if (c == 'x') { pf++; blancs(a_n ? n : 1); continue; }
        if (c == '(') {
            if (debut_groupe) faute("format : un seul niveau de parentheses");
            pf++; debut_groupe = pf; repetition = a_n ? n : 1;
            continue;
        }
        if (!strchr("iafeld", c) || !c) faute("format : descripteur inconnu");
        if (arret_fin) return 0;
        if (a_n && !reste) reste = n;
        const char *lettre = pf++;
        *largeur = 0; *decimales = -1;
        while (isdigit((unsigned char)*pf)) *largeur = *largeur * 10 + *pf++ - '0';
        if (*pf == '.') for (*decimales = 0, pf++; isdigit((unsigned char)*pf); pf++) *decimales = *decimales * 10 + *pf - '0';
        if (*largeur > 100 || *decimales > 60) faute("format : largeur trop grande");
        if (reste > 1) reste--, pf = lettre;            /* 3i5 : le meme descripteur, encore */
        else reste = 0;
        return c;
    }
}
void f77_debut(const char *f)
{
    fmt = pf = f;
    debut_groupe = NULL; colonne_ecrite = 0; repetition = reste = 0;
    if (f) {
        while (*pf == ' ') pf++;
        if (*pf == '(') pf++;
    }
}
/* le descripteur de la donnee suivante ; le format recommence sur une nouvelle ligne s'il est epuise */
static int suivant(int *w, int *d)
{
    int c = avance(w, d, 0);
    if (!c) {
        putchar('\n'); colonne_ecrite = 0;
        f77_debut(fmt);
        c = avance(w, d, 0);
        if (!c) faute("format sans descripteur pour les donnees");
    }
    return c;
}
static void ajuste(const char *s, int w)
{
    int n = strlen(s);
    if (w && n > w) { while (w--) putchar('*'), colonne_ecrite++; return; }
    blancs(w - n);
    met(s);
}
static void nombre(double x, long entier, int est_entier)
{
    char t[400];
    int w, d, c = suivant(&w, &d);
    if (c == 'i') snprintf(t, sizeof t, "%ld", est_entier ? entier : (long)x);
    else if (c == 'f') snprintf(t, sizeof t, "%.*f", d < 0 ? 6 : d, x);
    else if (c == 'e' || c == 'd') snprintf(t, sizeof t, "%.*E", d < 1 ? 5 : d - 1, x);
    else if (est_entier) snprintf(t, sizeof t, "%ld", entier);
    else snprintf(t, sizeof t, "%g", x);
    ajuste(t, w);
}
void f77_ecrit_i(long v)
{
    if (fmt) { nombre(v, v, 1); return; }
    char t[32];
    snprintf(t, sizeof t, " %ld", v);
    met(t);
}
void f77_ecrit_d(double x)
{
    if (fmt) { nombre(x, 0, 0); return; }
    char t[64];
    snprintf(t, sizeof t, " %.10g", x);
    if (!strpbrk(t, ".en")) strcat(t, ".");
    met(t);
}
void f77_ecrit_l(long v)
{
    int w = 0, d;
    if (fmt) suivant(&w, &d);
    else blancs(1);
    ajuste(v ? "T" : "F", w);
}
void f77_ecrit_c(const char *s, long n)
{
    int w = 0, d;
    if (fmt) suivant(&w, &d);
    else blancs(1);
    if (w) { blancs(w - n); if (n > w) n = w; }
    for (long i = 0; i < n && s[i]; i++) putchar(s[i]), colonne_ecrite++;
}
void f77_fin(void)
{
    if (fmt) { int w, d; avance(&w, &d, 1); }
    putchar('\n');
}

/* ---------- lecture libre ---------- */
void f77_debut_lecture(void) { fflush(stdout); }
/* le mot suivant ; les virgules et les blancs separent */
static void mot(char *t, size_t n)
{
    int c;
    do c = getchar(); while (c != EOF && (isspace(c) || c == ','));
    if (c == EOF) faute("fin des donnees");
    size_t k = 0;
    if (c == '\'' || c == '"') {
        int q = c;
        while ((c = getchar()) != EOF && c != q) if (k < n - 1) t[k++] = c;
    } else {
        do { if (k < n - 1) t[k++] = c; c = getchar(); } while (c != EOF && !isspace(c) && c != ',');
    }
    t[k] = 0;
}
void f77_lit_i(long *v)
{
    char t[64], *f;
    mot(t, sizeof t);
    *v = strtol(t, &f, 10);
    if (*f || f == t) faute("entier attendu");
}
void f77_lit_d(double *v)
{
    char t[64], *f;
    mot(t, sizeof t);
    for (char *p = t; *p; p++) if (*p == 'd' || *p == 'D') *p = 'e';
    *v = strtod(t, &f);
    if (*f || f == t) faute("nombre attendu");
}
void f77_lit_l(long *v)
{
    char t[64];
    mot(t, sizeof t);
    const char *p = t + (*t == '.');
    if (tolower((unsigned char)*p) != 't' && tolower((unsigned char)*p) != 'f') faute("T ou F attendu");
    *v = tolower((unsigned char)*p) == 't';
}
void f77_copie(char *d, long nd, const char *s, long ns)
{
    for (long i = 0; i < nd; i++) d[i] = i < ns ? s[i] : ' ';
}
void f77_lit_c(char *d, long n)
{
    char t[4097];
    mot(t, sizeof t);
    f77_copie(d, n, t, strlen(t));
}
/* comparaison de textes : le plus court est complete par des blancs */
long f77_compare(const char *a, long na, const char *b, long nb)
{
    for (long i = 0; i < na || i < nb; i++) {
        unsigned char x = i < na ? a[i] : ' ', y = i < nb ? b[i] : ' ';
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}
long f77_indice(const char *a, long na, const char *b, long nb)
{
    for (long i = 0; i + nb <= na; i++) if (!memcmp(a + i, b, nb)) return i + 1;
    return 0;
}

/* ---------- calcul ---------- */
long f77_idiv(long a, long b)
{
    if (!b) faute("division entiere par zero");
    return b == -1 ? (long)-(unsigned long)a : a / b;
}
long f77_imod(long a, long b)
{
    if (!b) faute("mod par zero");
    return b == -1 ? 0 : a % b;
}
long f77_ipuissance(long a, long n)
{
    if (n < 0) return a == 1 ? 1 : a == -1 ? (n & 1 ? -1 : 1) : 0;
    unsigned long r = 1, b = a;
    for (; n; n >>= 1, b *= b) if (n & 1) r *= b;
    return r;
}
double f77_dpuissance(double a, long n)
{
    double r = 1;
    for (unsigned long k = n < 0 ? -(unsigned long)n : (unsigned long)n; k; k >>= 1, a *= a) if (k & 1) r *= a;
    return n < 0 ? 1 / r : r;
}
long f77_iabs(long a) { return a < 0 ? -a : a; }
long f77_nint(double x) { return (long)(x < 0 ? x - 0.5 : x + 0.5); }
double f77_dmod(double a, double b) { return fmod(a, b); }
long f77_imax(long a, long b) { return a > b ? a : b; }
long f77_imin(long a, long b) { return a < b ? a : b; }
double f77_dmax(double a, double b) { return a > b ? a : b; }
double f77_dmin(double a, double b) { return a < b ? a : b; }
long f77_isign(long a, long b) { a = a < 0 ? -a : a; return b < 0 ? -a : a; }
double f77_dsign(double a, double b) { a = fabs(a); return b < 0 ? -a : a; }
