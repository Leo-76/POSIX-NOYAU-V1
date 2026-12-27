/* c17 : decoupage en mots et preprocesseur */
enum { T_FIN, T_IDENT, T_NOMBRE, T_CAR, T_CHAINE, T_PONCT };
typedef struct cache { struct cache *s; const char *nom; } Cache;          /* macros deja deployees */
typedef struct mot {
    int genre, ligne;
    char *t;                        /* texte tel qu'ecrit */
    const char *fichier;
    char debut, blanc;              /* premier de sa ligne ; precede d'un blanc */
    Cache *cache;
    struct mot *s;
} Mot;
typedef struct macro { char *nom; int fonction, variadique, nparam; char **param; Mot *corps; int special; struct macro *s; } Macro;

/* c17 ne libere rien : les petits objets sont pris dans de grandes reserves, ce qui evite
   de faire parcourir a malloc une liste de centaines de milliers de blocs */
static void *zalloc(size_t n)
{
    static char *libre;
    static size_t reste;
    n = (n + 16) & ~(size_t)15;
    if (n > reste) {
        size_t bloc = n > 16384 ? n : 1 << 20;
        char *p = malloc(bloc);
        if (!p) { fputs("c17: memoire insuffisante\n", stderr); exit(1); }
        memset(p, 0, bloc);
        if (bloc != 1 << 20) return p;
        libre = p; reste = bloc;
    }
    void *r = libre;
    libre += n; reste -= n;
    return r;
}
static char *copie(const char *s, size_t n) { char *d = zalloc(n + 1); memcpy(d, s, n); return d; }
static void erreur_en(const char *fichier, int ligne, const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    fprintf(stderr, "%s:%d: erreur: ", fichier ? fichier : "c17", ligne);
    vfprintf(stderr, fmt, a);
    fputc('\n', stderr);
    va_end(a);
    exit(1);
}
#define ERR_MOT(m, ...) erreur_en((m)->fichier, (m)->ligne, __VA_ARGS__)

static int est(Mot *m, const char *s) { return (m->genre == T_PONCT || m->genre == T_IDENT) && !strcmp(m->t, s); }
static Mot *nouveau_mot(int genre, const char *t, size_t n, Mot *modele)
{
    Mot *m = zalloc(sizeof *m);
    if (modele) *m = *modele;
    m->genre = genre; m->t = copie(t, n); m->s = NULL;
    return m;
}
static Mot *clone(Mot *m) { Mot *c = zalloc(sizeof *c); *c = *m; c->s = NULL; return c; }

/* ---------- decoupage ---------- */
static const char *ponctuations[] = { "...", "<<=", ">>=", "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||",
    "+=", "-=", "*=", "/=", "%=", "&=", "^=", "|=", "##" };
static Mot *decoupe(const char *fichier, const char *src)
{
    /* les barres obliques en fin de ligne recollent les lignes ; on garde le compte */
    size_t n = strlen(src), j = 0;
    char *t = zalloc(n + 2);
    int *num = zalloc((n + 2) * sizeof *num), ligne = 1;
    for (size_t i = 0; i < n; ) {
        if (src[i] == '\\' && src[i + 1] == '\n') { i += 2; ligne++; continue; }
        if (src[i] == '\r' && src[i + 1] == '\n') { i++; continue; }
        num[j] = ligne;
        if (src[i] == '\n') ligne++;
        t[j++] = src[i++];
    }
    num[j] = ligne;
    Mot tete = { 0 }, *fin = &tete;
    int debut = 1, blanc = 0;
    const char *p = t;
    while (*p) {
        if (*p == '\n') { debut = 1; blanc = 0; p++; continue; }
        if (isspace((unsigned char)*p)) { blanc = 1; p++; continue; }
        if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; blanc = 1; continue; }
        if (p[0] == '/' && p[1] == '*') {
            const char *q = strstr(p + 2, "*/");
            if (!q) erreur_en(fichier, num[p - t], "commentaire non ferme");
            p = q + 2; blanc = 1; continue;
        }
        const char *d = p;
        int genre;
        if (isdigit((unsigned char)*p) || (*p == '.' && isdigit((unsigned char)p[1]))) {
            genre = T_NOMBRE;
            for (p++; isalnum((unsigned char)*p) || *p == '_' || *p == '.' || ((*p == '+' || *p == '-') && strchr("eEpP", p[-1])); p++) { }
        } else if (*p == '"' || *p == '\'' || ((*p == 'L' || *p == 'U' || *p == 'u') && (p[1] == '"' || p[1] == '\'')) || (p[0] == 'u' && p[1] == '8' && p[2] == '"')) {
            while (*p != '"' && *p != '\'') p++;
            char g = *p++;
            genre = g == '"' ? T_CHAINE : T_CAR;
            while (*p && *p != g && *p != '\n') p += *p == '\\' && p[1] ? 2 : 1;
            if (*p != g) erreur_en(fichier, num[d - t], "%c non ferme", g);
            p++;
        } else if (isalpha((unsigned char)*p) || *p == '_') {
            genre = T_IDENT;
            while (isalnum((unsigned char)*p) || *p == '_') p++;
        } else {
            genre = T_PONCT;
            size_t l = 1;
            for (unsigned k = 0; k < sizeof ponctuations / sizeof *ponctuations; k++)
                if (!strncmp(p, ponctuations[k], strlen(ponctuations[k]))) { l = strlen(ponctuations[k]); break; }
            p += l;
        }
        Mot *m = zalloc(sizeof *m);
        m->genre = genre; m->t = copie(d, p - d); m->fichier = fichier; m->ligne = num[d - t]; m->debut = debut; m->blanc = blanc;
        fin = fin->s = m;
        debut = 0; blanc = 0;
    }
    Mot *m = zalloc(sizeof *m);
    m->genre = T_FIN; m->t = ""; m->fichier = fichier; m->ligne = num[j]; m->debut = 1;
    fin->s = m;
    return tete.s;
}
