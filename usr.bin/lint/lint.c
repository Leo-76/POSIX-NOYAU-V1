/* lint fichier.c ... : signale des tournures suspectes. Il ne fait pas le preprocesseur et ne verifie pas les types :
   il lit les mots du source. */
#include <libc.h>

enum { MOT, NOMBRE, CHAINE, SIGNE, FIN_ };
struct jeton { int genre, ligne; char *t; };
static struct jeton *j;
static long nj, capj;
static const char *fichier;
static int remarques;

static void dit(int ligne, const char *msg, const char *quoi)
{
    printf("%s:%d: %s%s%s\n", fichier, ligne, msg, quoi ? " : " : "", quoi ? quoi : "");
    remarques++;
}
static void ajoute(int genre, int ligne, const char *d, size_t n)
{
    if (nj == capj) j = realloc(j, (capj = capj * 2 + 1024) * sizeof *j);
    char *t = malloc(n + 1);
    if (!j || !t) { dprintf(2, "lint: memoire insuffisante\n"); exit(2); }
    memcpy(t, d, n); t[n] = 0;
    j[nj++] = (struct jeton){ genre, ligne, t };
}
/* les mots du source, sans commentaires ni lignes du preprocesseur */
static void decoupe(const char *s)
{
    int ligne = 1, debut = 1;
    nj = 0;
    while (*s) {
        if (*s == '\n') { ligne++; debut = 1; s++; continue; }
        if (isspace((unsigned char)*s)) { s++; continue; }
        if (*s == '#' && debut) {
            while (*s && *s != '\n') { if (*s == '\\' && s[1] == '\n') s++, ligne++; s++; }
            continue;
        }
        debut = 0;
        if (s[0] == '/' && s[1] == '/') { while (*s && *s != '\n') s++; continue; }
        if (s[0] == '/' && s[1] == '*') {
            for (s += 2; *s && !(s[0] == '*' && s[1] == '/'); s++) if (*s == '\n') ligne++;
            if (*s) s += 2;
            continue;
        }
        const char *d = s;
        if (*s == '"' || *s == '\'') {
            for (s++; *s && *s != *d && *s != '\n'; s++) if (*s == '\\' && s[1]) s++;
            if (*s == *d) s++;
            ajoute(*d == '"' ? CHAINE : NOMBRE, ligne, d, s - d);
        } else if (isalpha((unsigned char)*s) || *s == '_') {
            while (isalnum((unsigned char)*s) || *s == '_') s++;
            ajoute(MOT, ligne, d, s - d);
        } else if (isdigit((unsigned char)*s)) {
            while (isalnum((unsigned char)*s) || *s == '.') s++;
            ajoute(NOMBRE, ligne, d, s - d);
        } else {
            static const char *const longs[] = { "<<=", ">>=", "...", "==", "!=", "<=", ">=", "&&", "||", "->", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<", ">>", NULL };
            size_t n = 1;
            for (int i = 0; longs[i]; i++) if (!strncmp(s, longs[i], strlen(longs[i]))) { n = strlen(longs[i]); break; }
            s += n;
            ajoute(SIGNE, ligne, d, n);
        }
    }
    for (int i = 0; i < 4; i++) ajoute(FIN_, ligne, "", 0);
    nj -= 4;
}
static int est(long i, const char *t) { return i >= 0 && i < nj && !strcmp(j[i].t, t); }
/* le jeton qui ferme la parenthese ou l'accolade ouverte en i */
static long ferme(long i)
{
    const char *o = j[i].t, *f = *o == '(' ? ")" : *o == '{' ? "}" : "]";
    int n = 0;
    for (; i < nj; i++) {
        if (est(i, o)) n++;
        else if (est(i, f) && !--n) return i;
    }
    return nj - 1;
}
static int est_type(const char *t)
{
    static const char *const types[] = { "int", "char", "long", "short", "unsigned", "signed", "float", "double", "size_t", "ssize_t", "FILE",
        "u8", "u16", "u32", "u64", "off_t", "pid_t", "time_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t", NULL };
    for (int i = 0; types[i]; i++) if (!strcmp(t, types[i])) return 1;
    return 0;
}
/* variables locales jamais reprises apres leur declaration */
static void inutilisees(long a, long b)
{
    for (long i = a + 1; i < b; i++) {
        if (j[i].genre != MOT || !(est_type(j[i].t) || est(i, "struct")) || !(est(i - 1, "{") || est(i - 1, ";") || est(i - 1, "}") || est(i - 1, "static") || est(i - 1, "const") || est(i - 1, "("))) continue;
        if (est(i - 1, "(") && !est(i - 2, "for")) continue;
        long k = i;
        if (est(k, "struct")) k += 2;
        else while (k < b && (est_type(j[k].t) || est(k, "const"))) k++;
        for (;;) {                                       /* les declarateurs, separes par des virgules */
            while (est(k, "*") || est(k, "const")) k++;
            if (k >= b || j[k].genre != MOT) break;
            long nom = k++, usages = 0;
            for (long u = a; u < b; u++) if (u != nom && j[u].genre == MOT && !strcmp(j[u].t, j[nom].t) && !est(u - 1, ".") && !est(u - 1, "->")) usages++;
            if (!usages && !est(k, "(")) dit(j[nom].ligne, "variable jamais utilisee", j[nom].t);
            int profondeur = 0;
            while (k < b && !(!profondeur && (est(k, ",") || est(k, ";") || est(k, ")")))) {
                if (est(k, "(") || est(k, "[") || est(k, "{")) profondeur++;
                if (est(k, ")") || est(k, "]") || est(k, "}")) profondeur--;
                k++;
            }
            if (!est(k, ",")) break;
            k++;
        }
    }
}
/* le nombre de conversions d'un format */
static int conversions(const char *f)
{
    int n = 0;
    for (; *f; f++) {
        if (*f != '%') continue;
        if (f[1] == '%') { f++; continue; }
        for (f++; *f && strchr("-+ #0123456789.lhzjtL*", *f); f++) if (*f == '*') n++;
        if (!*f) break;
        n++;
    }
    return n;
}
static void formats(long i)
{
    int rang = !strcmp(j[i].t, "printf") ? 0 : !strcmp(j[i].t, "fprintf") || !strcmp(j[i].t, "dprintf") || !strcmp(j[i].t, "sprintf") ? 1
             : !strcmp(j[i].t, "snprintf") ? 2 : -1;
    if (rang < 0 || !est(i + 1, "(")) return;
    long f = ferme(i + 1), k = i + 2;
    int arg = 0, profondeur = 0, voulu = -1, donnes = 0;
    for (; k < f; k++) {
        if (est(k, "(") || est(k, "[") || est(k, "{")) profondeur++;
        else if (est(k, ")") || est(k, "]") || est(k, "}")) profondeur--;
        else if (!profondeur && est(k, ",")) { arg++; if (voulu >= 0) donnes++; continue; }
        if (arg == rang && !profondeur && voulu < 0 && j[k].genre == CHAINE) {
            voulu = 0;
            while (j[k].genre == CHAINE) voulu += conversions(j[k].t), k++;
            k--;
            if (!est(k + 1, ",") && k + 1 != f) return;     /* format compose : on ne juge pas */
        }
    }
    if (voulu >= 0 && voulu != donnes) dit(j[i].ligne, "nombre d'arguments different du format", j[i].t);
}
static void corps(long a, long b)
{
    inutilisees(a, b);
    for (long i = a; i < b; i++) {
        if ((est(i, "if") || est(i, "while")) && est(i + 1, "(")) {
            long f = ferme(i + 1);
            int p = 0;
            for (long k = i + 1; k < f; k++) {
                if (est(k, "(")) p++;
                if (est(k, ")")) p--;
                if (p == 1 && est(k, "=")) dit(j[k].ligne, "affectation dans une condition (= pour == ?)", NULL);
            }
            if (est(i, "if") && est(f + 1, ";")) dit(j[f].ligne, "if sans instruction", NULL);
        }
        if ((est(i, "return") || est(i, "break") || est(i, "continue") || est(i, "goto")) && (est(i - 1, ";") || est(i - 1, "{") || est(i - 1, "}"))) {
            long k = i;
            int p = 0;
            while (k < b && !(!p && est(k, ";"))) {
                if (est(k, "(") || est(k, "{")) p++;
                if (est(k, ")") || est(k, "}")) p--;
                k++;
            }
            k++;
            if (k < b && !est(k, "}") && !est(k, "case") && !est(k, "default") && !est(k, "else") && !est(k + 1, ":"))
                dit(j[k].ligne, "instruction jamais atteinte", NULL);
        }
        if (j[i].genre == MOT) formats(i);
    }
}
static void examine(void)
{
    for (long i = 0; i < nj; i++) {
        if (est(i, "{")) { i = ferme(i); continue; }      /* structures et initialisations */
        if (j[i].genre != MOT || !est(i + 1, "(")) continue;
        long f = ferme(i + 1);
        if (!est(f + 1, "{")) continue;
        long b = ferme(f + 1), debut = i;
        while (debut > 0 && !est(debut - 1, ";") && !est(debut - 1, "}")) debut--;
        int statique = 0, rien = 0, pointeur = 0;
        for (long k = debut; k < i; k++) { statique |= est(k, "static"); rien |= est(k, "void"); pointeur |= est(k, "*"); }
        if (statique) {
            long usages = 0;
            for (long u = 0; u < nj; u++) if (u != i && j[u].genre == MOT && !strcmp(j[u].t, j[i].t) && (u < f + 1 || u > b)) usages++;
            if (!usages) dit(j[i].ligne, "fonction static jamais utilisee", j[i].t);
        }
        if ((!rien || pointeur) && debut < i && strcmp(j[i].t, "main")) {
            long k = f + 1;
            while (k < b && !est(k, "return") && !est(k, "exit") && !est(k, "_exit") && !est(k, "abort")) k++;
            if (k == b) dit(j[b].ligne, "fonction avec une valeur mais sans return", j[i].t);
        }
        corps(f + 1, b);
        i = b;
    }
}
int main(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: lint fichier.c ...\n"); return 2; }
    for (int a = 1; a < ac; a++) {
        fichier = av[a];
        int fd = open(fichier, O_RDONLY);
        struct stat st;
        char *s = NULL;
        if (fd >= 0 && !fstat(fd, &st) && (s = malloc(st.st_size + 1))) {
            long n = 0;
            for (ssize_t k; n < (long)st.st_size && (k = read(fd, s + n, st.st_size - n)) > 0; ) n += k;
            s[n] = 0;
        }
        if (fd >= 0) close(fd);
        if (!s) { perror(fichier); return 2; }
        decoupe(s);
        examine();
        free(s);
    }
    return remarques != 0;
}
