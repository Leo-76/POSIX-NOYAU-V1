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

/* ---------- macros ---------- */
#define NMAC 1024
static Macro *macros[NMAC];
static unsigned hache(const char *s) { unsigned h = 2166136261u; while (*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static Macro *cherche_macro(const char *n)
{
    for (Macro *m = macros[hache(n) % NMAC]; m; m = m->s) if (!strcmp(m->nom, n)) return m;
    return NULL;
}
static void retire_macro(const char *n)
{
    for (Macro **p = &macros[hache(n) % NMAC]; *p; p = &(*p)->s) if (!strcmp((*p)->nom, n)) { *p = (*p)->s; return; }
}
static Macro *pose_macro(const char *n)
{
    retire_macro(n);
    Macro *m = zalloc(sizeof *m);
    m->nom = copie(n, strlen(n));
    unsigned h = hache(n) % NMAC;
    m->s = macros[h]; macros[h] = m;
    return m;
}
static void definis_texte(const char *nom, const char *valeur)
{
    Macro *m = pose_macro(nom);
    Mot *t = decoupe("<commande>", valeur), tete = { 0 }, *f = &tete;
    for (; t->genre != T_FIN; t = t->s) f = f->s = clone(t);
    m->corps = tete.s;
}

static int dans_cache(Cache *c, const char *n) { for (; c; c = c->s) if (!strcmp(c->nom, n)) return 1; return 0; }
static Cache *ajoute_cache(Cache *c, const char *n) { Cache *x = zalloc(sizeof *x); x->nom = n; x->s = c; return x; }

static char *texte_de(Mot *m, Mot *jusqua)          /* recolle des mots en une chaine */
{
    size_t n = 1;
    for (Mot *p = m; p != jusqua && p->genre != T_FIN; p = p->s) n += strlen(p->t) + 1;
    char *d = zalloc(n), *q = d;
    for (Mot *p = m; p != jusqua && p->genre != T_FIN; p = p->s) {
        if (p != m && p->blanc) *q++ = ' ';
        strcpy(q, p->t); q += strlen(p->t);
    }
    return d;
}
static Mot *chaine_de(Mot *arg, Mot *modele)
{
    char *s = texte_de(arg, NULL), *d = zalloc(2 * strlen(s) + 3), *q = d;
    *q++ = '"';
    for (char *p = s; *p; p++) { if (*p == '"' || *p == '\\') *q++ = '\\'; *q++ = *p; }
    *q++ = '"';
    return nouveau_mot(T_CHAINE, d, q - d, modele);
}
static Mot *colle(Mot *a, Mot *b)
{
    char *s = zalloc(strlen(a->t) + strlen(b->t) + 1);
    strcpy(s, a->t); strcat(s, b->t);
    Mot *m = decoupe(a->fichier, s);
    if (m->genre == T_FIN || m->s->genre != T_FIN) ERR_MOT(a, "## ne forme pas un mot : %s", s);
    Mot *c = clone(a);
    c->genre = m->genre; c->t = m->t;
    return c;
}
static Mot *expanse_liste(Mot *m);
static int rang_param(Macro *mc, Mot *m)
{
    if (m->genre != T_IDENT) return -1;
    for (int i = 0; i < mc->nparam; i++) if (!strcmp(mc->param[i], m->t)) return i;
    return -1;
}
/* le corps de la macro, arguments substitues ; les listes d'arguments finissent par T_FIN */
static Mot *substitue(Macro *mc, Mot **args, Mot *appel)
{
    Mot tete = { 0 }, *f = &tete;
    for (Mot *c = mc->corps; c; c = c->s) {
        int i;
        if (mc->fonction && est(c, "#") && c->s && (i = rang_param(mc, c->s)) >= 0) { f = f->s = chaine_de(args[i], c); c = c->s; continue; }
        if (est(c, "##") && c->s) {
            c = c->s;
            i = rang_param(mc, c);
            Mot *droite = i >= 0 ? args[i] : c;
            /* ", ## __VA_ARGS__" sans argument supprime la virgule */
            if (i >= 0 && mc->variadique && i == mc->nparam - 1 && f != &tete && est(f, ",")) {
                if (droite->genre == T_FIN) { Mot *p = &tete; while (p->s != f) p = p->s; f = p; f->s = NULL; }
                else for (Mot *a = droite; a->genre != T_FIN; a = a->s) f = f->s = clone(a);
                continue;
            }
            if (i >= 0 && droite->genre == T_FIN) continue;
            if (f == &tete) f = f->s = clone(droite);
            else {
                Mot *k = colle(f, droite);
                f->genre = k->genre; f->t = k->t;
            }
            if (i >= 0) for (Mot *a = droite->s; a->genre != T_FIN; a = a->s) f = f->s = clone(a);
            continue;
        }
        if ((i = rang_param(mc, c)) >= 0) {
            Mot *a = c->s && est(c->s, "##") ? args[i] : expanse_liste(args[i]);
            for (int premier = 1; a->genre != T_FIN; a = a->s, premier = 0) { f = f->s = clone(a); if (premier) f->blanc = c->blanc; }
            continue;
        }
        f = f->s = clone(c);
    }
    for (Mot *p = tete.s; p; p = p->s) { p->fichier = appel->fichier; p->ligne = appel->ligne; p->debut = 0; }
    return tete.s;
}
/* si *pm commence un appel de macro, le remplace par son expansion */
static int deploie(Mot **pm)
{
    Mot *m = *pm;
    if (m->genre != T_IDENT || dans_cache(m->cache, m->t)) return 0;
    Macro *mc = cherche_macro(m->t);
    if (!mc) return 0;
    Mot *apres = m->s, *corps;
    if (mc->special) {
        char b[32];
        if (mc->special == 1) snprintf(b, sizeof b, "%d", m->ligne), corps = nouveau_mot(T_NOMBRE, b, strlen(b), m);
        else { char *s = zalloc(strlen(m->fichier) + 3); sprintf(s, "\"%s\"", m->fichier); corps = nouveau_mot(T_CHAINE, s, strlen(s), m); }
        corps->s = apres; *pm = corps;
        return 1;
    }
    if (!mc->fonction) corps = substitue(mc, NULL, m);
    else {
        if (!est(apres, "(")) return 0;
        Mot **args = zalloc((mc->nparam + 1) * sizeof *args), *p = apres->s;
        int n = 0;
        for (;;) {
            Mot tete = { 0 }, *f = &tete;
            int prof = 0;
            while (p->genre != T_FIN && (prof || (!est(p, ")") && (!est(p, ",") || (mc->variadique && n >= mc->nparam - 1))))) {
                if (est(p, "(")) prof++;
                if (est(p, ")")) prof--;
                f = f->s = clone(p); p = p->s;
            }
            if (p->genre == T_FIN) ERR_MOT(m, "appel de la macro %s non ferme", m->t);
            Mot *z = clone(p); z->genre = T_FIN; z->t = ""; f->s = z;
            if (n < mc->nparam) args[n] = tete.s;
            n++;
            if (est(p, ")")) break;
            p = p->s;
        }
        if (mc->nparam == 0 && n == 1 && args[0] == NULL) n = 0;
        if (mc->variadique && n == mc->nparam - 1) { Mot *z = clone(p); z->genre = T_FIN; z->t = ""; args[n++] = z; }
        if (n != mc->nparam && !(mc->nparam == 0 && n == 1)) ERR_MOT(m, "nombre d'arguments incorrect pour %s", m->t);
        apres = p->s;
        corps = substitue(mc, args, m);
    }
    if (!corps) { *pm = apres; apres->debut |= m->debut; return 1; }
    for (Mot *c = corps; ; c = c->s) {
        c->cache = ajoute_cache(c->cache ? c->cache : m->cache, mc->nom);
        if (!c->s) { c->s = apres; break; }
    }
    corps->debut = m->debut; corps->blanc = m->blanc;
    *pm = corps;
    return 1;
}
static Mot *expanse_liste(Mot *m)          /* une copie de la liste, entierement expansee */
{
    Mot tete = { 0 }, *f = &tete;
    while (m->genre != T_FIN) {
        if (deploie(&m)) continue;
        f = f->s = clone(m); m = m->s;
    }
    f->s = clone(m);
    return tete.s;
}

/* ---------- directives ---------- */
static const char *chemins[16];
static int nchemins;
static int evalue_si(Mot *m);              /* dans c17_cc.h */

static char *lit_fichier(const char *chemin)
{
    FILE *f = strcmp(chemin, "-") ? fopen(chemin, "r") : stdin;
    if (!f) return NULL;
    size_t cap = 4096, n = 0, k;
    char *b = malloc(cap);
    while (b && (k = fread(b + n, 1, cap - n - 1, f)) > 0) {
        n += k;
        if (n + 1 >= cap) b = realloc(b, cap *= 2);
    }
    if (f != stdin) fclose(f);
    if (!b) return NULL;
    b[n] = 0;
    return b;
}
static Mot *fin_de_ligne(Mot *m) { while (!m->debut) m = m->s; return m; }
/* les mots de la ligne, termines par T_FIN */
static Mot *ligne_de(Mot *m)
{
    Mot tete = { 0 }, *f = &tete;
    for (; !m->debut; m = m->s) f = f->s = clone(m);
    Mot *z = clone(m); z->genre = T_FIN; z->t = ""; f->s = z;
    return tete.s;
}
static int condition(Mot *m)
{
    /* "defined" d'abord, puis les macros, puis les noms restants valent 0 */
    Mot *l = ligne_de(m), tete = { 0 }, *f = &tete;
    for (; l->genre != T_FIN; l = l->s) {
        if (est(l, "defined")) {
            Mot *x = l->s;
            int par = est(x, "(");
            if (par) x = x->s;
            if (x->genre != T_IDENT) ERR_MOT(l, "nom attendu apres defined");
            f = f->s = nouveau_mot(T_NOMBRE, cherche_macro(x->t) ? "1" : "0", 1, l);
            l = par ? x->s : x;
            continue;
        }
        f = f->s = clone(l);
    }
    f->s = clone(l);
    Mot *e = expanse_liste(tete.s);
    for (Mot *p = e; p->genre != T_FIN; p = p->s) if (p->genre == T_IDENT) { p->genre = T_NOMBRE; p->t = "0"; }
    return evalue_si(e);
}
/* saute un groupe inactif ; rend le "#" du #else, #elif ou #endif qui le clot */
static Mot *saute(Mot *m)
{
    int prof = 0;
    for (; m->genre != T_FIN; m = m->s) {
        if (!(m->debut && est(m, "#")) || m->s->debut) continue;
        const char *d = m->s->t;
        if (!strcmp(d, "if") || !strcmp(d, "ifdef") || !strcmp(d, "ifndef")) prof++;
        else if (!strcmp(d, "endif")) { if (!prof) return m; prof--; }
        else if (!prof && (!strcmp(d, "else") || !strcmp(d, "elif") || !strcmp(d, "elifdef") || !strcmp(d, "elifndef"))) return m;
    }
    ERR_MOT(m, "#if sans #endif");
    return m;
}
static void definition(Mot *m)
{
    if (m->debut || m->genre != T_IDENT) ERR_MOT(m, "nom de macro attendu");
    Macro *mc = pose_macro(m->t);
    Mot *p = m->s;
    if (!p->debut && est(p, "(") && !p->blanc) {
        mc->fonction = 1;
        mc->param = zalloc(128 * sizeof *mc->param);
        p = p->s;
        while (!est(p, ")")) {
            if (p->debut || mc->nparam >= 127) ERR_MOT(m, "liste de parametres incorrecte");
            if (est(p, "...")) { mc->variadique = 1; mc->param[mc->nparam++] = "__VA_ARGS__"; p = p->s; }
            else {
                if (p->genre != T_IDENT) ERR_MOT(p, "parametre attendu");
                mc->param[mc->nparam++] = p->t; p = p->s;
                if (est(p, "...")) { mc->variadique = 1; p = p->s; }
                else if (est(p, ",")) p = p->s;
            }
        }
        p = p->s;
    }
    Mot tete = { 0 }, *f = &tete;
    for (; !p->debut; p = p->s) f = f->s = clone(p);
    mc->corps = tete.s;
}
static Mot *ouvre_inclus(Mot *m, int *trouve)
{
    char nom[512], chemin[1024];
    int local = 0;
    Mot *l = ligne_de(m);
    if (l->genre != T_CHAINE && !est(l, "<")) l = expanse_liste(l);
    if (l->genre == T_CHAINE) { snprintf(nom, sizeof nom, "%.*s", (int)strlen(l->t) - 2, l->t + 1); local = 1; }
    else if (est(l, "<")) {
        Mot *q = l->s;
        while (q->genre != T_FIN && !est(q, ">")) q = q->s;
        if (q->genre == T_FIN) ERR_MOT(m, "> manquant");
        snprintf(nom, sizeof nom, "%s", texte_de(l->s, q));
    } else ERR_MOT(m, "#include : nom attendu");
    char *src = NULL;
    *trouve = 1;
    if (local && nom[0] != '/') {
        const char *b = strrchr(m->fichier, '/');
        if (b) snprintf(chemin, sizeof chemin, "%.*s/%s", (int)(b - m->fichier), m->fichier, nom);
        else snprintf(chemin, sizeof chemin, "%s", nom);
        src = lit_fichier(chemin);
    }
    if (!src && nom[0] == '/') snprintf(chemin, sizeof chemin, "%s", nom), src = lit_fichier(chemin);
    for (int i = 0; !src && i < nchemins; i++) snprintf(chemin, sizeof chemin, "%s/%s", chemins[i], nom), src = lit_fichier(chemin);
    if (!src) ERR_MOT(m, "en-tete introuvable : %s", nom);
    return decoupe(copie(chemin, strlen(chemin)), src);
}
/* les fichiers "#pragma once" */
static const char *une_fois[256];
static int nune_fois;

static Mot *preprocesse(Mot *m)
{
    Mot tete = { 0 }, *f = &tete;
    int profondeur = 0, inclusions = 0;
    while (m->genre != T_FIN || m->s) {
        if (m->genre == T_FIN) { m = m->s; continue; }          /* fin d'un fichier inclus */
        if (!(m->debut && est(m, "#"))) {
            if (deploie(&m)) continue;
            f = f->s = clone(m); m = m->s;
            continue;
        }
        Mot *d = m->s;
        if (d->debut) { m = d; continue; }
        Mot *a = d->s, *suite = fin_de_ligne(a);
        if (est(d, "include")) {
            if (++inclusions > 2000) ERR_MOT(d, "inclusions sans fin");
            int ok;
            Mot *inc = ouvre_inclus(a, &ok);
            int deja = 0;
            for (int i = 0; i < nune_fois; i++) deja |= !strcmp(une_fois[i], inc->fichier);
            if (deja) { m = suite; continue; }
            Mot *q = inc;
            while (q->genre != T_FIN) q = q->s;
            q->s = suite; m = inc;
            continue;
        }
        if (est(d, "define")) definition(a);
        else if (est(d, "undef")) { if (a->genre == T_IDENT) retire_macro(a->t); }
        else if (est(d, "if") || est(d, "ifdef") || est(d, "ifndef")) {
            int vrai = est(d, "if") ? condition(a) : (cherche_macro(a->t) != NULL) == est(d, "ifdef");
            profondeur++;
            m = suite;
            while (!vrai) {                                     /* chercher une branche active */
                Mot *h = saute(m), *k = h->s, *b = k->s;
                m = fin_de_ligne(b);
                if (est(k, "endif")) { profondeur--; break; }
                if (est(k, "else")) break;
                vrai = est(k, "elif") ? condition(b) : (cherche_macro(b->t) != NULL) == est(k, "elifdef");
            }
            continue;
        } else if (est(d, "else") || est(d, "elif") || est(d, "elifdef") || est(d, "elifndef")) {
            if (!profondeur) ERR_MOT(d, "#%s sans #if", d->t);
            Mot *h = saute(suite);                              /* une branche a deja ete prise */
            while (!est(h->s, "endif")) h = saute(fin_de_ligne(h->s->s));
            profondeur--;
            m = fin_de_ligne(h->s->s);
            continue;
        } else if (est(d, "endif")) { if (!profondeur--) ERR_MOT(d, "#endif sans #if"); }
        else if (est(d, "error")) ERR_MOT(d, "#error %s", texte_de(ligne_de(a), NULL));
        else if (est(d, "warning")) fprintf(stderr, "%s:%d: attention: %s\n", d->fichier, d->ligne, texte_de(ligne_de(a), NULL));
        else if (est(d, "pragma")) { if (est(a, "once") && nune_fois < 256) une_fois[nune_fois++] = d->fichier; }
        else if (!est(d, "line") && d->genre != T_NOMBRE) ERR_MOT(d, "directive inconnue : #%s", d->t);
        m = suite;
    }
    f->s = clone(m);
    return tete.s;
}
