/* c17 : types, declarations, expressions et instructions */

/* ---------- types ---------- */
enum { K_VOID, K_BOOL, K_CHAR, K_SHORT, K_INT, K_LONG, K_FLOTTANT, K_PTR, K_TABLEAU, K_STRUCT, K_FONCTION };
typedef struct membre Membre;
typedef struct type {
    int k, uns, taille, align;
    struct type *base;              /* pointe, element ou resultat */
    long n;                         /* nombre d'elements, -1 si inconnu */
    Membre *membres;
    int est_union, complet;
    struct type **params; int nparams, variadique, ancien;
    char **noms;                    /* noms des parametres */
} Type;
struct membre { char *nom; Type *type; int offset; Membre *s; };

static Type t_void = { K_VOID, 0, 1, 1 }, t_bool = { K_BOOL, 1, 1, 1 }, t_char = { K_CHAR, 0, 1, 1 }, t_uchar = { K_CHAR, 1, 1, 1 },
    t_short = { K_SHORT, 0, 2, 2 }, t_ushort = { K_SHORT, 1, 2, 2 }, t_int = { K_INT, 0, 4, 4 }, t_uint = { K_INT, 1, 4, 4 },
    t_long = { K_LONG, 0, 8, 8 }, t_ulong = { K_LONG, 1, 8, 8 }, t_float = { K_FLOTTANT, 0, 4, 4 }, t_double = { K_FLOTTANT, 0, 8, 8 }, t_ldouble = { K_FLOTTANT, 0, 16, 16 };

static Type *pointeur(Type *b) { Type *t = zalloc(sizeof *t); t->k = K_PTR; t->uns = 1; t->taille = t->align = 8; t->base = b; return t; }
static Type *tableau(Type *b, long n)
{
    Type *t = zalloc(sizeof *t);
    t->k = K_TABLEAU; t->base = b; t->n = n; t->align = b->align; t->taille = n < 0 ? 0 : (int)(b->taille * n);
    return t;
}
static int entier(Type *t) { return t->k >= K_BOOL && t->k <= K_LONG; }
static int scalaire(Type *t) { return entier(t) || t->k == K_PTR; }
static int agregat(Type *t) { return t->k == K_STRUCT || t->k == K_TABLEAU; }

/* ---------- symboles et portees ---------- */
typedef struct var {
    char *nom;
    Type *type;
    int local, offset;              /* place par rapport a rbp */
    int sym;                        /* indice du symbole objet */
    int enum_, typedef_;
    long valeur;
    struct var *s;
} Var;
typedef struct etiquette { char *nom; Type *type; struct etiquette *s; } Etiquette;
typedef struct portee { Var *vars; Etiquette *tags; struct portee *s; } Portee;
static Portee *portee;
static void entre(void) { Portee *p = zalloc(sizeof *p); p->s = portee; portee = p; }
static void sort(void) { portee = portee->s; }
static Var *cherche_var(const char *n)
{
    for (Portee *p = portee; p; p = p->s) for (Var *v = p->vars; v; v = v->s) if (!strcmp(v->nom, n)) return v;
    return NULL;
}
static Var *declare(const char *n, Type *t)
{
    Var *v = zalloc(sizeof *v);
    v->nom = copie(n, strlen(n)); v->type = t; v->sym = -1;
    v->s = portee->vars; portee->vars = v;
    return v;
}

/* ---------- arbre ---------- */
enum { N_NUM, N_VAR, N_AFFECTE, N_COMPOSE, N_POSTINC, N_ADRESSE, N_DEREF, N_MEMBRE, N_NON, N_COMPL, N_NEG,
       N_ADD, N_SUB, N_MUL, N_DIV, N_MOD, N_ET, N_OU, N_XOR, N_DECG, N_DECD, N_EQ, N_NE, N_LT, N_LE,
       N_ETLOG, N_OULOG, N_COND, N_VIRGULE, N_CONVERSION, N_APPEL, N_VA_DEBUT, N_VA_ARG, N_VA_COPIE, N_INIT, N_LITTERAL,
       /* instructions */
       I_RIEN, I_EXPR, I_SI, I_POUR, I_FAIRE, I_SELON, I_CAS, I_SORTIR, I_CONTINUER, I_ALLER, I_MARQUE, I_BLOC, I_RETOUR };
typedef struct noeud {
    int genre, op;
    Type *type;
    struct noeud *g, *d, *c, *init, *pas, *suite, *args;
    Var *var;
    long val;
    char *nom;
    Membre *membre;
    struct noeud *cas, *cas_suivant, *defaut;   /* switch */
    int lbl_fin, lbl_cont, lbl;
    Mot *mot;
} Noeud;

static Mot *mot;                    /* le mot courant */
static void avance(void) { mot = mot->s ? mot->s : mot; }
static int accepte(const char *s) { if (!est(mot, s)) return 0; avance(); return 1; }
static void exige(const char *s) { if (!accepte(s)) ERR_MOT(mot, "« %s » attendu avant « %s »", s, mot->t); }
static Noeud *noeud(int g) { Noeud *n = zalloc(sizeof *n); n->genre = g; n->mot = mot; return n; }
static Noeud *binaire(int g, Noeud *a, Noeud *b, Type *t) { Noeud *n = noeud(g); n->g = a; n->d = b; n->type = t; return n; }
static Noeud *constante(long v, Type *t) { Noeud *n = noeud(N_NUM); n->val = v; n->type = t; return n; }

static Noeud *expression(void), *affectation(void), *conditionnelle(void), *conversion_exp(void), *unaire(void);
static long constante_entiere(void);
static Type *specificateurs(int *stockage);
static Type *declarateur(Type *base, char **nom);
static int est_type(Mot *m);
static Var *chaine_anonyme(const char *octets, int n);
static Noeud *litteral_compose(Type *t);

/* ---------- conversions de types ---------- */
static Type *promu(Type *t) { return entier(t) && t->taille < 4 ? &t_int : t; }
static Type *commun(Type *a, Type *b, Mot *m)
{
    if (a->k == K_FLOTTANT || b->k == K_FLOTTANT) ERR_MOT(m, "les nombres a virgule ne sont pas compiles par c17");
    a = promu(a); b = promu(b);
    if (a->taille != b->taille) return a->taille > b->taille ? a : b;
    return a->uns ? a : b;
}
static Noeud *converti(Noeud *n, Type *t) { Noeud *c = noeud(N_CONVERSION); c->mot = n->mot; c->g = n; c->type = t; return c; }
/* un tableau ou une fonction employes comme valeur deviennent des pointeurs */
static Noeud *valeur(Noeud *n)
{
    if (n->type->k == K_TABLEAU) { Noeud *a = noeud(N_ADRESSE); a->g = n; a->type = pointeur(n->type->base); return a; }
    if (n->type->k == K_FONCTION) { Noeud *a = noeud(N_ADRESSE); a->g = n; a->type = pointeur(n->type); return a; }
    return n;
}
static void exige_scalaire(Noeud *n)
{
    if (n->type->k == K_FLOTTANT) ERR_MOT(n->mot, "les nombres a virgule ne sont pas compiles par c17");
    if (!scalaire(n->type)) ERR_MOT(n->mot, "valeur scalaire attendue");
}
static void modifiable(Noeud *n)
{
    if (!(n->genre == N_VAR || n->genre == N_LITTERAL || n->genre == N_DEREF || n->genre == N_MEMBRE) || n->type->k == K_TABLEAU || n->type->k == K_FONCTION)
        ERR_MOT(n->mot, "on ne peut pas affecter cette expression");
}
static Noeud *addition(Noeud *a, Noeud *b, int moins, Mot *m)
{
    a = valeur(a); b = valeur(b);
    exige_scalaire(a); exige_scalaire(b);
    if (a->type->k == K_PTR && b->type->k == K_PTR) {
        if (!moins) ERR_MOT(m, "addition de deux pointeurs");
        Noeud *d = binaire(N_SUB, a, b, &t_long);
        return binaire(N_DIV, d, constante(a->type->base->taille, &t_long), &t_long);
    }
    if (b->type->k == K_PTR) { if (moins) ERR_MOT(m, "soustraction d'un pointeur a un entier"); Noeud *x = a; a = b; b = x; }
    if (a->type->k == K_PTR) {
        Noeud *k = binaire(N_MUL, converti(b, &t_long), constante(a->type->base->taille, &t_long), &t_long);
        return binaire(moins ? N_SUB : N_ADD, a, k, a->type);
    }
    Type *t = commun(a->type, b->type, m);
    return binaire(moins ? N_SUB : N_ADD, converti(a, t), converti(b, t), t);
}
static Noeud *arithmetique(int g, Noeud *a, Noeud *b, Mot *m)
{
    a = valeur(a); b = valeur(b);
    exige_scalaire(a); exige_scalaire(b);
    if (g == N_DECG || g == N_DECD) { Type *t = promu(a->type); return binaire(g, converti(a, t), b, t); }
    Type *t = commun(a->type, b->type, m);
    return binaire(g, converti(a, t), converti(b, t), t);
}
static Noeud *comparaison(int g, Noeud *a, Noeud *b, Mot *m)
{
    a = valeur(a); b = valeur(b);
    exige_scalaire(a); exige_scalaire(b);
    Type *t = a->type->k == K_PTR ? a->type : b->type->k == K_PTR ? b->type : commun(a->type, b->type, m);
    Noeud *n = binaire(g, converti(a, t), converti(b, t), &t_int);
    n->op = t->uns;
    return n;
}
static Noeud *affecte(Noeud *a, Noeud *b, Mot *m)
{
    modifiable(a);
    b = valeur(b);
    if (a->type->k == K_STRUCT) {
        if (b->type != a->type) ERR_MOT(m, "structures de types differents");
    } else {
        exige_scalaire(a); exige_scalaire(b);
        b = converti(b, a->type);
    }
    return binaire(N_AFFECTE, a, b, a->type);
}

/* ---------- declarations ---------- */
static const char *message_constante = "expression non constante";
static int accepte_attributs(int *alignement)
{
    int vu = 0;
    while (est(mot, "__attribute__") || est(mot, "__asm__") || est(mot, "__extension__") || est(mot, "__restrict") || est(mot, "__inline__")) {
        int attribut = est(mot, "__attribute__") || est(mot, "__asm__");
        avance(); vu = 1;
        if (attribut && est(mot, "(")) {
            int p = 0;
            do {
                if (est(mot, "(")) p++;
                else if (est(mot, ")")) p--;
                else if (alignement && est(mot, "aligned") && est(mot->s, "(") && mot->s->s->genre == T_NOMBRE) *alignement = atoi(mot->s->s->t);
                avance();
            } while (p && mot->genre != T_FIN);
        }
    }
    return vu;
}
static int est_type(Mot *m)
{
    static const char *mots[] = { "void", "char", "short", "int", "long", "signed", "unsigned", "float", "double", "_Bool", "struct", "union", "enum",
        "const", "volatile", "restrict", "static", "extern", "typedef", "auto", "register", "inline", "_Noreturn", "_Alignas", "_Static_assert",
        "__builtin_va_list", "__attribute__", "__extension__", "__inline__", "_Complex", "_Atomic", "_Thread_local" };
    if (m->genre != T_IDENT) return 0;
    for (unsigned i = 0; i < sizeof mots / sizeof *mots; i++) if (!strcmp(m->t, mots[i])) return 1;
    Var *v = cherche_var(m->t);
    return v && v->typedef_;
}
static Type *cherche_tag(const char *n, int ici)
{
    for (Portee *p = portee; p; p = ici ? NULL : p->s) for (Etiquette *e = p->tags; e; e = e->s) if (!strcmp(e->nom, n)) return e->type;
    return NULL;
}
static void pose_tag(const char *n, Type *t) { Etiquette *e = zalloc(sizeof *e); e->nom = copie(n, strlen(n)); e->type = t; e->s = portee->tags; portee->tags = e; }

static Type *structure(int est_union)
{
    accepte_attributs(NULL);
    char *nom = NULL;
    if (mot->genre == T_IDENT) { nom = mot->t; avance(); }
    if (!est(mot, "{")) {
        if (!nom) ERR_MOT(mot, "nom de structure attendu");
        Type *t = cherche_tag(nom, est(mot, ";"));
        if (!t) { t = zalloc(sizeof *t); t->k = K_STRUCT; t->est_union = est_union; t->align = 1; pose_tag(nom, t); }
        return t;
    }
    avance();
    Type *t = nom ? cherche_tag(nom, 1) : NULL;
    if (!t || t->complet) {
        t = zalloc(sizeof *t); t->k = K_STRUCT; t->est_union = est_union; t->align = 1;
        if (nom) pose_tag(nom, t);
    }
    Membre tete = { 0 }, *f = &tete;
    int pos = 0, max = 0, al = 1;
    while (!accepte("}")) {
        if (accepte("_Static_assert")) { exige("("); if (!constante_entiere()) ERR_MOT(mot, "assertion fausse"); if (accepte(",")) avance(); exige(")"); exige(";"); continue; }
        int stockage = 0;
        Type *base = specificateurs(&stockage);
        int premier = 1;
        while (!accepte(";")) {
            if (!premier) exige(",");
            premier = 0;
            char *n = NULL;
            Type *mt = est(mot, ":") ? base : declarateur(base, &n);
            if (est(mot, ":")) ERR_MOT(mot, "les champs de bits ne sont pas compiles par c17");
            int force = 0;
            accepte_attributs(&force);
            if (mt->k == K_STRUCT && !mt->complet) ERR_MOT(mot, "membre de type incomplet");
            Membre *m = zalloc(sizeof *m);
            m->nom = n; m->type = mt;
            int a = force > mt->align ? force : mt->align;
            if (a > al) al = a;
            if (!est_union) { pos = (pos + a - 1) / a * a; m->offset = pos; pos += mt->taille; if (pos > max) max = pos; }
            else if (mt->taille > max) max = mt->taille;
            f = f->s = m;
        }
        if (premier) {                                  /* struct ou union sans nom, comme membre */
            if (base->k != K_STRUCT) continue;
            Membre *m = zalloc(sizeof *m);
            m->type = base;
            if (base->align > al) al = base->align;
            if (!est_union) { pos = (pos + base->align - 1) / base->align * base->align; m->offset = pos; pos += base->taille; if (pos > max) max = pos; }
            else if (base->taille > max) max = base->taille;
            f = f->s = m;
        }
    }
    int force = 0;
    accepte_attributs(&force);
    if (force > al) al = force;
    t->membres = tete.s; t->align = al; t->taille = (max + al - 1) / al * al; t->complet = 1;
    return t;
}
static Type *enumeration(void)
{
    char *nom = NULL;
    if (mot->genre == T_IDENT) { nom = mot->t; avance(); }
    if (!accepte("{")) { if (!nom) ERR_MOT(mot, "nom d'enumeration attendu"); return &t_int; }
    long v = 0;
    while (!accepte("}")) {
        if (mot->genre != T_IDENT) ERR_MOT(mot, "nom d'enumerateur attendu");
        char *n = mot->t;
        avance();
        if (accepte("=")) v = constante_entiere();
        Var *e = declare(n, &t_int);
        e->enum_ = 1; e->valeur = v++;
        if (!est(mot, "}")) exige(",");
    }
    return &t_int;
}
enum { S_TYPEDEF = 1, S_STATIC = 2, S_EXTERN = 4 };
static Type *specificateurs(int *stockage)
{
    Type *t = NULL;
    int longs = 0, courts = 0, signe = 0, non_signe = 0, base = 0;   /* base : 1 void, 2 char, 3 int, 4 float, 5 double, 6 bool */
    for (;;) {
        if (accepte_attributs(NULL)) continue;
        if (mot->genre != T_IDENT) break;
        if (accepte("typedef")) { *stockage |= S_TYPEDEF; continue; }
        if (accepte("static")) { *stockage |= S_STATIC; continue; }
        if (accepte("extern")) { *stockage |= S_EXTERN; continue; }
        if (accepte("const") || accepte("volatile") || accepte("restrict") || accepte("inline") || accepte("_Noreturn") || accepte("register") || accepte("auto")) continue;
        if (accepte("_Alignas")) { exige("("); if (est_type(mot)) { int s = 0; char *n = NULL; declarateur(specificateurs(&s), &n); } else constante_entiere(); exige(")"); continue; }
        if (est(mot, "_Thread_local") || est(mot, "_Atomic") || est(mot, "_Complex")) ERR_MOT(mot, "%s n'est pas compile par c17", mot->t);
        if (accepte("void")) { base = 1; continue; }
        if (accepte("char")) { base = 2; continue; }
        if (accepte("int")) { base = 3; continue; }
        if (accepte("float")) { base = 4; continue; }
        if (accepte("double")) { base = 5; continue; }
        if (accepte("_Bool")) { base = 6; continue; }
        if (accepte("short")) { courts++; continue; }
        if (accepte("long")) { longs++; continue; }
        if (accepte("signed")) { signe = 1; continue; }
        if (accepte("unsigned")) { non_signe = 1; continue; }
        if (!base && !courts && !longs && !signe && !non_signe && !t) {
            if (accepte("struct")) { t = structure(0); continue; }
            if (accepte("union")) { t = structure(1); continue; }
            if (accepte("enum")) { t = enumeration(); continue; }
            if (accepte("__builtin_va_list")) {
                static Type *va;
                if (!va) {
                    Type *s = zalloc(sizeof *s);
                    s->k = K_STRUCT; s->taille = 24; s->align = 8; s->complet = 1;
                    va = tableau(s, 1);
                }
                t = va; continue;
            }
            Var *v = cherche_var(mot->t);
            if (v && v->typedef_) { t = v->type; avance(); continue; }
        }
        break;
    }
    if (t) return t;
    if (base == 1) return &t_void;
    if (base == 6) return &t_bool;
    if (base == 4) return &t_float;
    if (base == 5) return longs ? &t_ldouble : &t_double;
    if (base == 2) return non_signe ? &t_uchar : &t_char;
    if (courts) return non_signe ? &t_ushort : &t_short;
    if (longs) return non_signe ? &t_ulong : &t_long;
    return non_signe ? &t_uint : &t_int;        /* "int" implicite : signed, unsigned */
}
static Type *ajuste_parametre(Type *t)
{
    if (t->k == K_TABLEAU) return pointeur(t->base);
    if (t->k == K_FONCTION) return pointeur(t);
    return t;
}
static Type *suffixes(Type *t)
{
    if (accepte("[")) {
        while (accepte("static") || accepte("const") || accepte("restrict") || accepte("volatile")) { }
        long n = -1;
        if (!est(mot, "]")) {
            if (est(mot, "*") && est(mot->s, "]")) avance();
            else {
                message_constante = "les tableaux de taille variable ne sont pas compiles par c17";
                n = constante_entiere();
                message_constante = "expression non constante";
                if (n < 0) ERR_MOT(mot, "taille de tableau negative");
            }
        }
        exige("]");
        return tableau(suffixes(t), n);
    }
    if (accepte("(")) {
        Type *f = zalloc(sizeof *f);
        f->k = K_FONCTION; f->base = t; f->taille = f->align = 1;
        f->params = zalloc(64 * sizeof *f->params); f->noms = zalloc(64 * sizeof *f->noms);
        if (accepte(")")) { f->ancien = 1; f->variadique = 1; return f; }
        if (est(mot, "void") && est(mot->s, ")")) { avance(); avance(); return f; }
        entre();
        do {
            if (accepte("...")) { f->variadique = 1; break; }
            if (!est_type(mot)) ERR_MOT(mot, "type de parametre attendu avant « %s » (les definitions a l'ancienne ne sont pas compilees)", mot->t);
            int s = 0;
            char *n = NULL;
            Type *pt = declarateur(specificateurs(&s), &n);
            accepte_attributs(NULL);
            if (f->nparams >= 63) ERR_MOT(mot, "trop de parametres");
            f->noms[f->nparams] = n; f->params[f->nparams++] = ajuste_parametre(pt);
        } while (accepte(","));
        sort();
        exige(")");
        return f;
    }
    return t;
}
static Type *declarateur(Type *t, char **nom)
{
    accepte_attributs(NULL);
    while (accepte("*")) {
        t = pointeur(t);
        while (accepte("const") || accepte("volatile") || accepte("restrict") || accepte_attributs(NULL)) { }
    }
    if (est(mot, "(") && (est(mot->s, "*") || est(mot->s, "(") || (mot->s->genre == T_IDENT && !est_type(mot->s)))) {
        /* declarateur entre parentheses : on lit d'abord ce qui suit la parenthese fermante */
        Mot *ouvre = mot;
        int p = 0;
        do { if (est(mot, "(")) p++; if (est(mot, ")")) p--; avance(); } while (p && mot->genre != T_FIN);
        t = suffixes(t);
        Mot *fin = mot;
        mot = ouvre->s;
        t = declarateur(t, nom);
        exige(")");
        mot = fin;
        return t;
    }
    if (mot->genre == T_IDENT) { *nom = mot->t; avance(); }
    return suffixes(t);
}
static Type *nom_de_type(void)
{
    int s = 0;
    char *n = NULL;
    Type *t = declarateur(specificateurs(&s), &n);
    if (n) ERR_MOT(mot, "nom inattendu dans un nom de type");
    return t;
}

/* ---------- litteraux ---------- */
static int echappement(const char **p)
{
    const char *s = *p;
    int c = (unsigned char)*s++;
    if (c != '\\') { *p = s; return c; }
    c = (unsigned char)*s++;
    switch (c) {
    case 'n': c = '\n'; break; case 't': c = '\t'; break; case 'r': c = '\r'; break; case 'a': c = 7; break; case 'b': c = 8; break;
    case 'f': c = 12; break; case 'v': c = 11; break; case 'e': c = 27; break;
    case 'x': { int v = 0; while (isxdigit((unsigned char)*s)) v = v * 16 + (isdigit((unsigned char)*s) ? *s - '0' : (*s | 32) - 'a' + 10), s++; c = v; break; }
    default:
        if (c >= '0' && c <= '7') { int v = c - '0'; for (int i = 0; i < 2 && *s >= '0' && *s <= '7'; i++) v = v * 8 + *s++ - '0'; c = v; }
    }
    *p = s;
    return c;
}
static Type *type_large(const char *t)
{
    if (*t == 'L') return &t_int;
    if (*t == 'U') return &t_uint;
    if (*t == 'u' && t[1] != '8') return &t_ushort;
    return NULL;
}
/* un caractere de la source (UTF-8) ou un echappement, pour les litteraux larges */
static unsigned caractere_large(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    if (*s == '\\' || *s < 0x80) {
        if (*s == '\\' && s[1] == 'x') {
            unsigned v = 0;
            for (s += 2; isxdigit(*s); s++) v = v * 16 + (isdigit(*s) ? *s - '0' : (*s | 32) - 'a' + 10);
            *p = (const char *)s;
            return v;
        }
        return (unsigned char)echappement(p);
    }
    int suite = *s >= 0xf0 ? 3 : *s >= 0xe0 ? 2 : 1;
    unsigned v = *s++ & (0x3f >> suite);
    while (suite-- && (*s & 0xc0) == 0x80) v = v << 6 | (*s++ & 0x3f);
    *p = (const char *)s;
    return v;
}
static Noeud *litteral_chaine(void)
{
    char *b = malloc(64);
    size_t n = 0, cap = 64;
    Type *large = NULL;
    for (Mot *m = mot; m->genre == T_CHAINE; m = m->s) if (type_large(m->t)) large = type_large(m->t);
    int larg = large ? large->taille : 1;
    while (mot->genre == T_CHAINE) {                    /* les litteraux voisins se suivent */
        const char *p = strchr(mot->t, '"') + 1, *fin = mot->t + strlen(mot->t) - 1;
        while (p < fin) {
            if (n + 8 > cap) b = realloc(b, cap = cap * 2 + 32);
            unsigned c = large ? caractere_large(&p) : (unsigned)echappement(&p);
            memcpy(b + n, &c, larg); n += larg;
        }
        avance();
    }
    if (n + 8 > cap) b = realloc(b, cap = n + 8);
    memset(b + n, 0, larg);
    Var *v = chaine_anonyme(b, (int)n + larg);
    if (large) v->type = tableau(large, n / larg + 1);
    Noeud *x = noeud(N_VAR);
    x->var = v; x->type = v->type;
    return x;
}
static Noeud *litteral_nombre(void)
{
    const char *s = mot->t;
    int hexa = s[0] == '0' && (s[1] | 32) == 'x';
    if (strchr(s, '.') || (!hexa && strpbrk(s, "eE")) || (hexa && strpbrk(s, "pP"))) ERR_MOT(mot, "les nombres a virgule ne sont pas compiles par c17");
    char *f;
    unsigned long v = strtoul(s, &f, 0);
    if ((s[0] == '0' && (s[1] | 32) == 'b')) v = strtoul(s + 2, &f, 2);
    int u = 0, l = 0;
    for (; *f; f++) if ((*f | 32) == 'u') u = 1; else if ((*f | 32) == 'l') l = 1; else ERR_MOT(mot, "nombre incorrect : %s", s);
    int decimal = s[0] != '0';
    Type *t;
    if (l) t = u || v >> 63 ? &t_ulong : &t_long;
    else if (u) t = v >> 32 ? &t_ulong : &t_uint;
    else if (v <= 0x7fffffff) t = &t_int;
    else if (!decimal && v <= 0xffffffffUL) t = &t_uint;
    else t = v >> 63 ? &t_ulong : &t_long;
    avance();
    return constante((long)v, t);
}

/* ---------- expressions ---------- */
static Var *fonction_courante;
static const char *nom_fonction = "";
static Membre *cherche_membre(Type *t, const char *nom, int *decal)
{
    for (Membre *m = t->membres; m; m = m->s) {
        if (m->nom) { if (!strcmp(m->nom, nom)) { *decal += m->offset; return m; } continue; }
        if (m->type->k != K_STRUCT) continue;
        int d = *decal + m->offset;
        Membre *x = cherche_membre(m->type, nom, &d);
        if (x) { *decal = d; return x; }
    }
    return NULL;
}
static Noeud *acces_membre(Noeud *g, Mot *m)
{
    if (g->type->k != K_STRUCT) ERR_MOT(m, "ce n'est pas une structure");
    if (mot->genre != T_IDENT) ERR_MOT(mot, "nom de membre attendu");
    int d = 0;
    Membre *x = cherche_membre(g->type, mot->t, &d);
    if (!x) ERR_MOT(mot, "membre inconnu : %s", mot->t);
    avance();
    Noeud *n = noeud(N_MEMBRE);
    n->g = g; n->membre = x; n->val = d; n->type = x->type;
    return n;
}
static Noeud *appel(Noeud *f)
{
    Mot *m = mot;
    Noeud *cible = valeur(f);
    if (cible->type->k != K_PTR || cible->type->base->k != K_FONCTION) ERR_MOT(m, "ce n'est pas une fonction");
    Type *tf = cible->type->base;
    if (tf->base->k == K_FLOTTANT) ERR_MOT(m, "les nombres a virgule ne sont pas compiles par c17");
    Noeud *args[64];
    int n = 0;
    while (!accepte(")")) {
        if (n) exige(",");
        if (n >= 64) ERR_MOT(m, "trop d'arguments");
        Noeud *a = valeur(affectation());
        if (n >= tf->nparams && !tf->variadique) ERR_MOT(m, "trop d'arguments");
        if (a->type->k == K_STRUCT) {
            if (n < tf->nparams && a->type != tf->params[n]) ERR_MOT(a->mot, "structures de types differents");
        } else {
            exige_scalaire(a);
            a = converti(a, n < tf->nparams ? tf->params[n] : promu(a->type));
        }
        args[n++] = a;
    }
    if (n < tf->nparams) ERR_MOT(m, "pas assez d'arguments");
    Noeud *x = noeud(N_APPEL);
    x->mot = m; x->g = cible; x->type = tf->base; x->val = n;
    x->args = NULL;
    for (int i = n - 1; i >= 0; i--) { args[i]->suite = x->args; x->args = args[i]; }
    return x;
}
static Noeud *primaire(void)
{
    Mot *m = mot;
    if (accepte("(")) {
        Noeud *n = expression();
        exige(")");
        return n;
    }
    if (m->genre == T_NOMBRE) return litteral_nombre();
    if (m->genre == T_CHAINE) return litteral_chaine();
    if (m->genre == T_CAR) {
        const char *p = strchr(m->t, '\'') + 1;
        Type *large = type_large(m->t);
        long c = large ? (long)caractere_large(&p) : (signed char)echappement(&p);
        avance();
        return constante(c, large ? large : &t_int);
    }
    if (accepte("sizeof") || accepte("_Alignof")) {
        int al = !strcmp(m->t, "_Alignof");
        Type *t;
        if (est(mot, "(") && est_type(mot->s)) { avance(); t = nom_de_type(); exige(")"); }
        else t = unaire()->type;
        if ((t->k == K_STRUCT && !t->complet) || (t->k == K_TABLEAU && t->n < 0)) ERR_MOT(m, "taille d'un type incomplet");
        return constante(al ? t->align : t->taille, &t_ulong);
    }
    if (accepte("__builtin_offsetof")) {
        exige("(");
        Type *t = nom_de_type();
        int decal = 0;
        exige(",");
        do {
            if (t->k != K_STRUCT || mot->genre != T_IDENT) ERR_MOT(mot, "membre attendu");
            Membre *x = cherche_membre(t, mot->t, &decal);
            if (!x) ERR_MOT(mot, "membre inconnu : %s", mot->t);
            t = x->type; avance();
            while (accepte("[")) { if (t->k != K_TABLEAU) ERR_MOT(mot, "indice hors d'un tableau"); t = t->base; decal += constante_entiere() * t->taille; exige("]"); }
        } while (accepte("."));
        exige(")");
        return constante(decal, &t_ulong);
    }
    if (accepte("__builtin_va_start")) {
        exige("(");
        Noeud *n = noeud(N_VA_DEBUT);
        n->g = valeur(affectation()); n->type = &t_void;
        while (!accepte(")")) avance();
        return n;
    }
    if (accepte("__builtin_va_end")) { exige("("); affectation(); exige(")"); return constante(0, &t_int); }
    if (accepte("__builtin_va_copy")) {
        exige("(");
        Noeud *n = noeud(N_VA_COPIE);
        n->g = valeur(affectation()); exige(",");
        n->d = valeur(affectation()); exige(")"); n->type = &t_void;
        return n;
    }
    if (accepte("__builtin_va_arg")) {
        exige("(");
        Noeud *n = noeud(N_VA_ARG);
        n->g = valeur(affectation()); exige(",");
        n->type = nom_de_type(); exige(")");
        if (!scalaire(n->type)) ERR_MOT(m, "va_arg : type non compile par c17");
        return n;
    }
    if (m->genre != T_IDENT) ERR_MOT(m, "expression attendue avant « %s »", m->t);
    if (est(m, "_Generic")) ERR_MOT(m, "_Generic n'est pas compile par c17");
    avance();
    if (!strcmp(m->t, "__func__")) {
        Var *v = chaine_anonyme(nom_fonction, (int)strlen(nom_fonction) + 1);
        Noeud *x = noeud(N_VAR);
        x->var = v; x->type = v->type;
        return x;
    }
    Var *v = cherche_var(m->t);
    if (!v) {
        if (!est(mot, "(")) ERR_MOT(m, "nom non declare : %s", m->t);
        ERR_MOT(m, "fonction non declaree : %s", m->t);
    }
    if (v->enum_) return constante(v->valeur, &t_int);
    if (v->typedef_) ERR_MOT(m, "type employe comme valeur : %s", m->t);
    Noeud *n = noeud(N_VAR);
    n->var = v; n->type = v->type; n->mot = m;
    return n;
}
static Noeud *dereference(Noeud *a, Mot *m)
{
    a = valeur(a);
    if (a->type->k != K_PTR) ERR_MOT(m, "on ne peut pas suivre ce qui n'est pas un pointeur");
    if (a->type->base->k == K_FONCTION) return a;
    Noeud *n = noeud(N_DEREF);
    n->g = a; n->type = a->type->base; n->mot = m;
    return n;
}
static Noeud *incremente(Noeud *a, int sens, int apres, Mot *m)
{
    modifiable(a);
    exige_scalaire(a);
    long pas = sens * (a->type->k == K_PTR ? a->type->base->taille : 1);
    if (apres) { Noeud *n = noeud(N_POSTINC); n->g = a; n->val = pas; n->type = a->type; return n; }
    Noeud *n = noeud(N_COMPOSE);
    n->g = a; n->d = constante(pas, &t_long); n->op = N_ADD; n->type = a->type; n->val = 0; n->c = constante(0, &t_long); n->c->type = &t_long;
    return n;
}
static Noeud *postfixes(Noeud *n)
{
    for (;;) {
        Mot *m = mot;
        if (accepte("[")) {
            Noeud *i = expression();
            exige("]");
            n = dereference(addition(n, i, 0, m), m);
        } else if (accepte("(")) n = appel(n);
        else if (accepte(".")) n = acces_membre(n, m);
        else if (accepte("->")) n = acces_membre(dereference(n, m), m);
        else if (accepte("++")) n = incremente(n, 1, 1, m);
        else if (accepte("--")) n = incremente(n, -1, 1, m);
        else return n;
    }
}
static Noeud *unaire(void)
{
    Mot *m = mot;
    if (accepte("++")) return incremente(unaire(), 1, 0, m);
    if (accepte("--")) return incremente(unaire(), -1, 0, m);
    if (accepte("&")) {
        Noeud *a = conversion_exp();
        if (!(a->genre == N_VAR || a->genre == N_LITTERAL || a->genre == N_DEREF || a->genre == N_MEMBRE || (a->genre == N_ADRESSE && a->g->type->k == K_FONCTION))) ERR_MOT(m, "adresse d'une expression sans adresse");
        if (a->genre == N_ADRESSE) return a;
        Noeud *n = noeud(N_ADRESSE);
        n->g = a; n->type = pointeur(a->type);
        return n;
    }
    if (accepte("*")) return dereference(conversion_exp(), m);
    if (accepte("+")) { Noeud *a = valeur(conversion_exp()); exige_scalaire(a); return converti(a, promu(a->type)); }
    if (accepte("-") || accepte("~")) {
        Noeud *a = valeur(conversion_exp());
        exige_scalaire(a);
        Type *t = promu(a->type);
        Noeud *n = noeud(m->t[0] == '-' ? N_NEG : N_COMPL);
        n->g = converti(a, t); n->type = t;
        return n;
    }
    if (accepte("!")) {
        Noeud *a = valeur(conversion_exp());
        exige_scalaire(a);
        Noeud *n = noeud(N_NON);
        n->g = a; n->type = &t_int;
        return n;
    }
    return postfixes(primaire());
}
static Noeud *postfixes(Noeud *n);
static Noeud *conversion_exp(void)
{
    if (est(mot, "(") && est_type(mot->s)) {
        Mot *m = mot;
        avance();
        Type *t = nom_de_type();
        exige(")");
        if (est(mot, "{")) return postfixes(litteral_compose(t));
        Noeud *a = valeur(conversion_exp());
        if (t->k != K_VOID) {
            if (t->k == K_FLOTTANT) ERR_MOT(m, "les nombres a virgule ne sont pas compiles par c17");
            if (!scalaire(t)) ERR_MOT(m, "conversion impossible");
            exige_scalaire(a);
        }
        Noeud *c = converti(a, t);
        c->mot = m;
        return c;
    }
    return unaire();
}
static const struct { const char *op; int prio, genre; } operateurs[] = {
    { "*", 10, N_MUL }, { "/", 10, N_DIV }, { "%", 10, N_MOD }, { "+", 9, N_ADD }, { "-", 9, N_SUB }, { "<<", 8, N_DECG }, { ">>", 8, N_DECD },
    { "<", 7, N_LT }, { "<=", 7, N_LE }, { ">", 7, -N_LT }, { ">=", 7, -N_LE }, { "==", 6, N_EQ }, { "!=", 6, N_NE },
    { "&", 5, N_ET }, { "^", 4, N_XOR }, { "|", 3, N_OU }, { "&&", 2, N_ETLOG }, { "||", 1, N_OULOG },
};
static Noeud *binaires(int min)
{
    Noeud *a = conversion_exp();
    for (;;) {
        unsigned k = 0;
        if (mot->genre != T_PONCT) return a;
        while (k < sizeof operateurs / sizeof *operateurs && strcmp(mot->t, operateurs[k].op)) k++;
        if (k == sizeof operateurs / sizeof *operateurs || operateurs[k].prio < min) return a;
        Mot *m = mot;
        avance();
        Noeud *b = binaires(operateurs[k].prio + 1);
        int g = operateurs[k].genre, inverse = g < 0;
        if (inverse) g = -g;
        if (g == N_ADD || g == N_SUB) a = addition(a, b, g == N_SUB, m);
        else if (g >= N_EQ && g <= N_LE) a = inverse ? comparaison(g, b, a, m) : comparaison(g, a, b, m);
        else if (g == N_ETLOG || g == N_OULOG) {
            a = valeur(a); b = valeur(b);
            exige_scalaire(a); exige_scalaire(b);
            a = binaire(g, a, b, &t_int);
        } else a = arithmetique(g, a, b, m);
    }
}
static Noeud *conditionnelle(void)
{
    Noeud *c = binaires(1);
    Mot *m = mot;
    if (!accepte("?")) return c;
    c = valeur(c);
    exige_scalaire(c);
    Noeud *a = valeur(expression());
    exige(":");
    Noeud *b = valeur(conditionnelle());
    Type *t;
    if (a->type->k == K_VOID || b->type->k == K_VOID) t = &t_void;
    else if (a->type->k == K_STRUCT) t = a->type;
    else if (a->type->k == K_PTR) t = a->type->base->k == K_VOID && b->type->k == K_PTR ? b->type : a->type;
    else if (b->type->k == K_PTR) t = b->type;
    else t = commun(a->type, b->type, m);
    Noeud *n = noeud(N_COND);
    n->c = c; n->g = t->k == K_STRUCT ? a : converti(a, t); n->d = t->k == K_STRUCT ? b : converti(b, t); n->type = t;
    return n;
}
static Noeud *affectation(void)
{
    static const struct { const char *op; int genre; } comp[] = { { "+=", N_ADD }, { "-=", N_SUB }, { "*=", N_MUL }, { "/=", N_DIV }, { "%=", N_MOD },
        { "&=", N_ET }, { "|=", N_OU }, { "^=", N_XOR }, { "<<=", N_DECG }, { ">>=", N_DECD } };
    Noeud *a = conditionnelle();
    Mot *m = mot;
    if (accepte("=")) return affecte(a, affectation(), m);
    for (unsigned k = 0; k < sizeof comp / sizeof *comp; k++) if (est(mot, comp[k].op)) {
        avance();
        modifiable(a);
        Noeud *b = valeur(affectation());
        exige_scalaire(a); exige_scalaire(b);
        int g = comp[k].genre;
        Noeud *n = noeud(N_COMPOSE);
        n->g = a; n->op = g; n->type = a->type; n->mot = m;
        Type *t;
        if (a->type->k == K_PTR) {
            if (g != N_ADD && g != N_SUB) ERR_MOT(m, "operation impossible sur un pointeur");
            t = &t_long;
            b = binaire(N_MUL, converti(b, t), constante(a->type->base->taille, t), t);
        } else if (g == N_DECG || g == N_DECD) t = promu(a->type);
        else { t = commun(a->type, b->type, m); b = converti(b, t); }
        n->d = b; n->c = constante(0, t);           /* n->c porte le type du calcul */
        return n;
    }
    return a;
}
static Noeud *expression(void)
{
    Noeud *a = affectation();
    Mot *m = mot;
    while (accepte(",")) {
        Noeud *b = valeur(affectation());
        a = binaire(N_VIRGULE, a, b, b->type);
        a->mot = m;
    }
    return a;
}

/* ---------- constantes ---------- */
static long tronque(long v, Type *t)
{
    if (t->k == K_BOOL) return v != 0;
    if (t->taille == 1) return t->uns ? (long)(unsigned char)v : (long)(signed char)v;
    if (t->taille == 2) return t->uns ? (long)(unsigned short)v : (long)(short)v;
    if (t->taille == 4) return t->uns ? (long)(unsigned)v : (long)(int)v;
    return v;
}
/* valeur d'une expression constante ; "sym" recoit la variable dont on prend l'adresse */
static long evalue(Noeud *n, Var **sym);
static long adresse_de(Noeud *n, Var **sym)
{
    if (n->genre == N_VAR && !n->var->local && sym) { *sym = n->var; return 0; }
    if (n->genre == N_MEMBRE) return adresse_de(n->g, sym) + n->val;
    if (n->genre == N_DEREF) return evalue(n->g, sym);
    ERR_MOT(n->mot, "%s", message_constante);
    return 0;
}
static long evalue(Noeud *n, Var **sym)
{
    long a, b;
    switch (n->genre) {
    case N_NUM: return tronque(n->val, n->type);
    case N_ADRESSE: return adresse_de(n->g, sym);
    case N_CONVERSION: a = evalue(n->g, sym); return n->type->k == K_VOID || n->type->taille == 8 ? a : tronque(a, n->type);
    case N_NEG: return tronque(-evalue(n->g, NULL), n->type);
    case N_COMPL: return tronque(~evalue(n->g, NULL), n->type);
    case N_NON: return !evalue(n->g, NULL);
    case N_COND: return evalue(n->c, NULL) ? evalue(n->g, sym) : evalue(n->d, sym);
    case N_ETLOG: return evalue(n->g, NULL) && evalue(n->d, NULL);
    case N_OULOG: return evalue(n->g, NULL) || evalue(n->d, NULL);
    case N_VIRGULE: return evalue(n->d, sym);
    case N_ADD: return tronque(evalue(n->g, sym) + evalue(n->d, sym), n->type);
    case N_SUB: a = evalue(n->g, sym); return tronque(a - evalue(n->d, NULL), n->type);
    case N_VAR: if ((n->type->k == K_TABLEAU || n->type->k == K_FONCTION) && sym && !n->var->local) { *sym = n->var; return 0; } break;
    default: break;
    }
    if (!n->g || !n->d) ERR_MOT(n->mot, "%s", message_constante);
    a = evalue(n->g, NULL); b = evalue(n->d, NULL);
    int u = n->genre >= N_EQ && n->genre <= N_LE ? n->op : n->type->uns;
    switch (n->genre) {
    case N_MUL: a *= b; break;
    case N_DIV: case N_MOD:
        if (!b) ERR_MOT(n->mot, "division par zero dans une constante");
        if (u) a = n->genre == N_DIV ? (long)((unsigned long)a / (unsigned long)b) : (long)((unsigned long)a % (unsigned long)b);
        else if (b == -1) a = n->genre == N_DIV ? (long)(0 - (unsigned long)a) : 0;
        else a = n->genre == N_DIV ? a / b : a % b;
        break;
    case N_ET: a &= b; break; case N_OU: a |= b; break; case N_XOR: a ^= b; break;
    case N_DECG: a = (long)((unsigned long)a << (b & 63)); break;
    case N_DECD: a = u ? (long)((unsigned long)a >> (b & 63)) : a >> (b & 63); break;
    case N_EQ: return a == b; case N_NE: return a != b;
    case N_LT: return u ? (unsigned long)a < (unsigned long)b : a < b;
    case N_LE: return u ? (unsigned long)a <= (unsigned long)b : a <= b;
    default: ERR_MOT(n->mot, "%s", message_constante);
    }
    return tronque(a, n->type);
}
static long constante_entiere(void)
{
    Noeud *n = conditionnelle();
    return evalue(n, NULL);
}
static int evalue_si(Mot *m)
{
    Mot *garde = mot;
    Portee *p = portee;
    portee = NULL; entre();
    mot = m;
    long v = constante_entiere();
    if (mot->genre != T_FIN) ERR_MOT(mot, "condition #if incorrecte");
    mot = garde; portee = p;
    return v != 0;
}
