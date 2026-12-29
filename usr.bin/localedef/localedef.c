/* localedef [-c] [-f charmap] [-i source] [-u jeu] nom
   nom sans '/' : /usr/share/locale/nom/locale ; sinon le fichier nomme. */
#include "localedef.h"

struct loc_car cars[MAXCAR];
unsigned ncars, niveaux, indefini;
char chaines[32768];
size_t nchaines;
int avertissements, utf8 = 1;
char echappement = '\\', commentaire = '#';

static FILE *source;
static const char *nom_source = "(entree)";
static int numero;
static char jeu[64] = "UTF-8";
static unsigned mbmax = 4;
static struct { char *nom; long code; } symboles[MAXSYM];
static int nsym;

_Noreturn void fatal(const char *fmt, const char *arg)
{
    dprintf(2, "localedef: %s:%d: ", nom_source, numero);
    dprintf(2, fmt, arg);
    dprintf(2, "\n");
    exit(4);
}
void avertit(const char *fmt, const char *arg)
{
    dprintf(2, "localedef: %s:%d: attention : ", nom_source, numero);
    dprintf(2, fmt, arg);
    dprintf(2, "\n");
    avertissements++;
}
/* le caractere de code donne, ajoute au besoin ; la table reste triee */
struct loc_car *caractere(unsigned code)
{
    unsigned a = 0, b = ncars;
    while (a < b) {
        unsigned m = (a + b) / 2;
        if (cars[m].code == code) return &cars[m];
        if (cars[m].code < code) a = m + 1; else b = m;
    }
    if (ncars == MAXCAR) fatal("%s", "trop de caracteres");
    memmove(cars + a + 1, cars + a, (ncars - a) * sizeof *cars);
    ncars++;
    memset(&cars[a], 0, sizeof *cars);
    cars[a].code = code;
    for (int i = 0; i < LOC_NIVEAUX; i++) cars[a].poids[i] = ~0U;
    return &cars[a];
}
void mot_ajoute(const char *mot, const char *valeur)
{
    size_t a = strlen(mot) + 1, b = strlen(valeur) + 1;
    if (nchaines + a + b > sizeof chaines) fatal("%s", "trop de texte");
    memcpy(chaines + nchaines, mot, a); memcpy(chaines + nchaines + a, valeur, b);
    nchaines += a + b;
}
/* noms des caracteres du jeu portable, pour les codes 0 a 127 ; plusieurs noms separes par une espace */
static const char *const portables[128] = {
    "NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "alert BEL", "backspace BS", "tab HT", "newline LF",
    "vertical-tab VT", "form-feed FF", "carriage-return CR", "SO", "SI", "DLE", "DC1", "DC2", "DC3", "DC4", "NAK", "SYN",
    "ETB", "CAN", "EM", "SUB", "ESC", "IS4 FS", "IS3 GS", "IS2 RS", "IS1 US", "space", "exclamation-mark", "quotation-mark",
    "number-sign", "dollar-sign", "percent-sign", "ampersand", "apostrophe", "left-parenthesis", "right-parenthesis",
    "asterisk", "plus-sign", "comma", "hyphen hyphen-minus", "period full-stop", "slash solidus", "zero", "one", "two",
    "three", "four", "five", "six", "seven", "eight", "nine", "colon", "semicolon", "less-than-sign", "equals-sign",
    "greater-than-sign", "question-mark", "commercial-at", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
    "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "left-square-bracket", "backslash reverse-solidus",
    "right-square-bracket", "circumflex circumflex-accent", "underscore low-line", "grave-accent", "a", "b", "c", "d", "e",
    "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z",
    "left-brace left-curly-bracket", "vertical-line", "right-brace right-curly-bracket", "tilde", "DEL" };
/* le code d'un nom symbolique (sans chevrons), ou -1 */
static long symbole(const char *nom, size_t n)
{
    for (int i = 0; i < nsym; i++) if (strlen(symboles[i].nom) == n && !memcmp(symboles[i].nom, nom, n)) return symboles[i].code;
    for (int c = 0; c < 128; c++)
        for (const char *p = portables[c]; *p;) {
            size_t l = strcspn(p, " ");
            if (l == n && !memcmp(p, nom, n)) return c;
            p += l + (p[l] == ' ');
        }
    if (n >= 5 && nom[0] == 'U') {
        char *f; long v = strtol(nom + 1, &f, 16);
        if (f == nom + n && v <= 0x10ffff) return v;
    }
    return -1;
}
static long decode_utf8(const unsigned char **p)
{
    const unsigned char *s = *p; long v = *s++;
    int n = v >= 0xf0 ? 3 : v >= 0xe0 ? 2 : v >= 0xc0 ? 1 : 0;
    if (n) { v &= 0x3f >> n; while (n-- && (*s & 0xc0) == 0x80) v = v << 6 | (*s++ & 63); }
    *p = s;
    return v;
}
/* \dNNN, \xNN, \NNN : un octet ; rend sa valeur ou -1 */
static int octet_echappe(const char **p)
{
    const char *s = *p;
    if (*s != echappement) return -1;
    int base = s[1] == 'd' ? 10 : s[1] == 'x' ? 16 : 8, k = 0, v = 0;
    s += base == 8 ? 1 : 2;
    for (; k < 3; k++, s++) {
        int c = *s >= '0' && *s <= '9' ? *s - '0' : (*s | 32) >= 'a' && (*s | 32) <= 'f' ? (*s | 32) - 'a' + 10 : 99;
        if (c >= base) break;
        v = v * base + c;
    }
    if (!k || v > 255) return -1;
    *p = s;
    return v;
}
const char *element(const char *p, long *code)
{
    if (*p == '<') {
        const char *f = p + 1;
        while (*f && *f != '>') f += *f == echappement && f[1] ? 2 : 1;
        if (!*f) return NULL;
        *code = symbole(p + 1, f - p - 1);
        return *code < 0 ? NULL : f + 1;
    }
    unsigned char o[8]; int n = 0, c;
    while (n < 4 && (c = octet_echappe(&p)) >= 0) {
        o[n++] = c;
        if (!utf8) break;
        int veut = o[0] >= 0xf0 ? 4 : o[0] >= 0xe0 ? 3 : o[0] >= 0xc0 ? 2 : 1;
        if (n == veut) break;
    }
    if (n) {
        o[n] = 0;
        const unsigned char *q = o;
        *code = utf8 ? decode_utf8(&q) : o[0];
        return p;
    }
    if (*p == echappement && p[1]) p++;
    else if (!*p) return NULL;
    if (utf8) { const unsigned char *q = (const unsigned char *)p; *code = decode_utf8(&q); return (const char *)q; }
    *code = (unsigned char)*p;
    return p + 1;
}
/* une ligne logique : commentaires et lignes vides sautes, continuations jointes, blancs de tete otes */
static char *lit_ligne(FILE *f, char com, char ech)
{
    static char l[8192];
    size_t n = 0; int c;
    for (;;) {
        c = getc(f);
        if (c == EOF && !n) return NULL;
        if (c == '\n') numero++;
        if (c != '\n' && c != EOF) { if (n >= sizeof l - 1) fatal("%s", "ligne trop longue"); l[n++] = c; continue; }
        int k = 0;
        while (k < (int)n && l[n - 1 - k] == ech) k++;
        if (k & 1 && c != EOF) { n--; continue; }
        l[n] = 0;
        char *d = l;
        while (*d == ' ' || *d == '\t') d++;
        if (*d && *d != com) return d;
        n = 0;
        if (c == EOF) return NULL;
    }
}
static char *rendue;
void ligne_rend(const char *l) { static char t[8192]; snprintf(t, sizeof t, "%s", l); rendue = t; }
char *ligne_source(void)
{
    if (rendue) { char *l = rendue; rendue = NULL; return l; }
    return lit_ligne(source, commentaire, echappement);
}
static void lit_charmap(const char *chemin)
{
    FILE *f = fopen(chemin, "r");
    if (!f) { perror(chemin); exit(4); }
    nom_source = chemin; numero = 0;
    char com = '#', ech = '\\', *l;
    int dans = 0, vu = 0;
    mbmax = 1;
    while ((l = lit_ligne(f, com, ech))) {
        char a[64] = "", b[64] = "";
        size_t n = strcspn(l, " \t");
        if (n >= sizeof a) n = sizeof a - 1;
        memcpy(a, l, n);
        char *s = l + n; while (*s == ' ' || *s == '\t') s++;
        n = strcspn(s, " \t"); if (n >= sizeof b) n = sizeof b - 1;
        memcpy(b, s, n);
        if (!strcmp(a, "<code_set_name>")) { char *g = b; if (*g == '"') g++, g[strcspn(g, "\"")] = 0; snprintf(jeu, sizeof jeu, "%s", g); }
        else if (!strcmp(a, "<mb_cur_max>")) mbmax = atoi(b);
        else if (!strcmp(a, "<comment_char>")) com = *b;
        else if (!strcmp(a, "<escape_char>")) ech = *b;
        else if (!strcmp(a, "CHARMAP")) {
            dans = vu = 1;
            utf8 = !strcmp(jeu, "UTF-8") || !strcmp(jeu, "utf-8");
            if (!utf8 && mbmax != 1) fatal("%s : seuls UTF-8 et les jeux d'un octet sont pris en charge", jeu);
        } else if (!strcmp(a, "END")) dans = 0;
        else if (dans) {
            size_t lg = strlen(a);
            if (*a != '<' || lg < 3 || a[lg - 1] != '>') fatal("ligne de charmap incorrecte : %s", l);
            if (strstr(a, "..")) fatal("%s", "les intervalles de charmap ne sont pas pris en charge");
            char garde = echappement; echappement = ech;
            const char *p = b; unsigned char o[8]; int k = 0, c;
            while (k < 7 && (c = octet_echappe(&p)) >= 0) o[k++] = c;
            echappement = garde;
            if (!k) fatal("codage incorrect : %s", b);
            o[k] = 0;
            const unsigned char *q = o;
            if (nsym == MAXSYM) fatal("%s", "charmap trop grande");
            symboles[nsym].nom = strndup(a + 1, lg - 2);
            symboles[nsym++].code = utf8 ? decode_utf8(&q) : o[0];
        }
    }
    fclose(f);
    if (!vu) fatal("%s", "section CHARMAP absente");
    utf8 = !strcmp(jeu, "UTF-8") || !strcmp(jeu, "utf-8");
}
static int ecrit_tout(int f, const void *b, size_t n) { return write(f, b, n) == (ssize_t)n ? 0 : -1; }
int main(int ac, char **av)
{
    static const char *u = "usage: localedef [-c] [-f charmap] [-i source] [-u jeu] nom";
    const char *charmap = NULL, *entree = NULL, *code_set = NULL;
    int forcer = 0, o;
    while ((o = getopt(ac, av, "cf:i:u:")) != -1)
        if (o == 'c') forcer = 1; else if (o == 'f') charmap = optarg; else if (o == 'i') entree = optarg; else if (o == 'u') code_set = optarg;
        else { dprintf(2, "%s\n", u); return 4; }
    if (optind != ac - 1) { dprintf(2, "%s\n", u); return 4; }
    const char *nom = av[optind];
    if (code_set) { snprintf(jeu, sizeof jeu, "%s", code_set); utf8 = !strcmp(jeu, "UTF-8") || !strcmp(jeu, "utf-8"); mbmax = utf8 ? 4 : 1; }
    if (charmap) lit_charmap(charmap);
    else mbmax = utf8 ? 4 : 1;
    source = entree ? fopen(entree, "r") : stdin;
    if (!source) { perror(entree); return 4; }
    nom_source = entree ? entree : "(entree)"; numero = 0;
    mot_ajoute("charmap", jeu);
    static const char *const cats[] = { "LC_CTYPE", "LC_COLLATE", "LC_MONETARY", "LC_NUMERIC", "LC_TIME", "LC_MESSAGES" };
    int vues = 0;
    char *l;
    while ((l = ligne_source())) {
        if (!strncmp(l, "comment_char", 12) || !strncmp(l, "escape_char", 11)) {
            char *s = l + strcspn(l, " \t"); while (*s == ' ' || *s == '\t') s++;
            if (*l == 'c') commentaire = *s; else echappement = *s;
            continue;
        }
        int k = 0;
        l[strcspn(l, " \t")] = 0;
        while (k < 6 && strcmp(l, cats[k])) k++;
        if (k == 6) fatal("categorie inconnue : %s", l);
        if (vues & 1 << k) fatal("categorie repetee : %s", l);
        vues |= 1 << k;
        categorie(cats[k]);
    }
    /* les categories absentes restent celles de la locale POSIX ; les caracteres doivent tout de meme exister */
    if (!(vues & 1)) categorie_posix("LC_CTYPE");
    if (avertissements && !forcer) { dprintf(2, "localedef: rien n'est ecrit (-c pour ecrire malgre les avertissements)\n"); return 4; }
    char chemin[PATH_MAX];
    if (strchr(nom, '/')) snprintf(chemin, sizeof chemin, "%s", nom);
    else {
        mkdir(LOC_DOSSIER, 0755);
        snprintf(chemin, sizeof chemin, "%s/%s", LOC_DOSSIER, nom);
        if (mkdir(chemin, 0755) && errno != EEXIST) { perror(chemin); return 4; }
        snprintf(chemin, sizeof chemin, "%s/%s/locale", LOC_DOSSIER, nom);
    }
    struct loc_entete e = { .mbmax = mbmax, .ncar = ncars, .niveaux = niveaux, .indefini = indefini, .nchaines = nchaines };
    memcpy(e.magie, LOC_MAGIE, 4);
    int f = open(chemin, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0 || ecrit_tout(f, &e, sizeof e) || ecrit_tout(f, cars, ncars * sizeof *cars) || ecrit_tout(f, chaines, nchaines) || close(f)) {
        perror(chemin);
        if (f >= 0) unlink(chemin);
        return 4;
    }
    return avertissements ? 1 : 0;
}
