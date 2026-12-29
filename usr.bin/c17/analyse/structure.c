/* c17 : types, declarations, expressions et instructions */

/* ---------- types ---------- */
enum { K_VOID, K_BOOL, K_CHAR, K_SHORT, K_INT, K_LONG, K_FLOTTANT, K_PTR, K_TABLEAU, K_STRUCT, K_FONCTION };
typedef struct membre Membre;
typedef struct noeud Noeud;
typedef struct var Var;
typedef struct type {
    int k, uns, taille, align;
    struct type *base;              /* pointe, element ou resultat */
    long n;                         /* nombre d'elements, -1 si inconnu */
    Membre *membres;
    int est_union, complet;
    struct type **params; int nparams, variadique, ancien;
    char **noms;                    /* noms des parametres */
    int nanciens;                   /* definition a l'ancienne : nombre de noms */
    int qual;                       /* Q_CONST, Q_VOLATILE */
    int var;                        /* taille variable, ou pointe sur un tel tableau */
    Noeud *ne;                      /* nombre d'elements calcule a l'execution */
    long cache;                     /* place (rbp) de la taille en octets, une fois calculee */
    Var **vars;                     /* parametres nommes du prototype */
    struct type *complexe;          /* _Complex : le type des deux parties */
    struct type *sans, *copies, *copie_suivante;      /* le type sans qualificatif, et ses formes qualifiees */
} Type;
struct membre { char *nom; Type *type; int offset; Membre *s; int bit, largeur; };   /* champ de bits : largeur > 0 */

static Type t_void = { K_VOID, 0, 1, 1 }, t_bool = { K_BOOL, 1, 1, 1 }, t_char = { K_CHAR, 0, 1, 1 }, t_uchar = { K_CHAR, 1, 1, 1 },
    t_short = { K_SHORT, 0, 2, 2 }, t_ushort = { K_SHORT, 1, 2, 2 }, t_int = { K_INT, 0, 4, 4 }, t_uint = { K_INT, 1, 4, 4 },
    t_long = { K_LONG, 0, 8, 8 }, t_ulong = { K_LONG, 1, 8, 8 }, t_float = { K_FLOTTANT, 0, 4, 4 }, t_double = { K_FLOTTANT, 0, 8, 8 }, t_ldouble = { K_FLOTTANT, 0, 16, 16 };
/* types distincts pour _Generic et les champs de bits, identiques par ailleurs */
static Type t_schar = { K_CHAR, 0, 1, 1 }, t_llong = { K_LONG, 0, 8, 8 }, t_ullong = { K_LONG, 1, 8, 8 }, t_enum = { K_INT, 0, 4, 4 };

enum { Q_CONST = 1, Q_VOLATILE = 2, Q_ATOMIC = 4 };
static Type *nu(Type *t) { return t->sans ? t->sans : t; }
static Type *tableau(Type *b, long n);
static Type *qualifie(Type *t, int q)
{
    if (!q) return t;
    if (t->k == K_TABLEAU) {
        Type *a = tableau(qualifie(t->base, q), t->n);
        a->ne = t->ne; a->var |= t->var; a->cache = t->cache;
        return a;
    }
    q |= t->qual;
    Type *o = nu(t);
    for (Type *c = o->copies; c; c = c->copie_suivante) if (c->qual == q) return c;
    Type *c = zalloc(sizeof *c);
    *c = *o; c->qual = q; c->sans = o; c->copies = NULL;
    c->copie_suivante = o->copies; o->copies = c;
    return c;
}
/* une structure completee apres coup : ses formes qualifiees le sont aussi */
static void recopie_qualifies(Type *t)
{
    for (Type *c = t->copies; c; c = c->copie_suivante) { c->membres = t->membres; c->align = t->align; c->taille = t->taille; c->complet = t->complet; }
}
static Type *pointeur(Type *b) { Type *t = zalloc(sizeof *t); t->k = K_PTR; t->uns = 1; t->taille = t->align = 8; t->base = b; t->var = b->var; return t; }
static Type *tableau(Type *b, long n)
{
    Type *t = zalloc(sizeof *t);
    t->k = K_TABLEAU; t->base = b; t->n = n; t->align = b->align; t->taille = n < 0 ? 0 : (int)(b->taille * n);
    t->var = b->var;
    return t;
}
static int entier(Type *t) { return t->k >= K_BOOL && t->k <= K_LONG; }
static int reel(Type *t) { return t->k == K_FLOTTANT; }
static int etendu(Type *t) { return t->k == K_FLOTTANT && t->taille == 16; }          /* long double */
/* la valeur est-elle representee par l'adresse de l'objet ? */
static int par_adresse(Type *t) { return t->k == K_STRUCT || etendu(t); }
static int scalaire(Type *t) { return entier(t) || reel(t) || t->k == K_PTR; }
static int agregat(Type *t) { return t->k == K_STRUCT || t->k == K_TABLEAU; }

/* ---------- symboles et portees ---------- */
struct var {
    char *nom;
    Type *type;
    int local, offset;              /* place par rapport a rbp */
    int sym;                        /* indice du symbole objet */
    int enum_, typedef_;
    long valeur;
    int vla;                        /* tableau de taille variable : la place contient son adresse */
    int tls;                        /* _Thread_local */
    struct var *s;
};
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
       N_ETLOG, N_OULOG, N_COND, N_VIRGULE, N_CONVERSION, N_CLASSE, N_APPEL, N_VA_DEBUT, N_VA_ARG, N_VA_COPIE, N_INIT, N_LITTERAL, N_TAILLE, N_ECHANGE, N_CAS_ATOMIQUE, N_BARRIERE,
       /* instructions */
       I_RIEN, I_EXPR, I_SI, I_POUR, I_FAIRE, I_SELON, I_CAS, I_SORTIR, I_CONTINUER, I_ALLER, I_MARQUE, I_BLOC, I_RETOUR, I_TAILLE, I_VLA, I_ASM };
struct noeud {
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
    Type *vt;                       /* N_TAILLE, I_TAILLE */
    struct assembleur *as;          /* I_ASM */
    long double ld;                 /* constante long double */
};

static Mot *mot;                    /* le mot courant */
static void avance(void) { mot = mot->s ? mot->s : mot; }
static int accepte(const char *s) { if (!est(mot, s)) return 0; avance(); return 1; }
static void exige(const char *s) { if (!accepte(s)) ERR_MOT(mot, "« %s » attendu avant « %s »", s, mot->t); }
static Noeud *noeud(int g) { Noeud *n = zalloc(sizeof *n); n->genre = g; n->mot = mot; return n; }
static Noeud *binaire(int g, Noeud *a, Noeud *b, Type *t) { Noeud *n = noeud(g); n->g = a; n->d = b; n->type = t; return n; }
static Noeud *constante(long v, Type *t) { Noeud *n = noeud(N_NUM); n->val = v; n->type = t; return n; }

static Noeud *expression(void), *affectation(void), *conditionnelle(void), *conversion_exp(void), *unaire(void);
static long constante_entiere(void);
static long evalue(Noeud *n, Var **sym);
static Type *specificateurs(int *stockage);
static Type *declarateur(Type *base, char **nom);
static Noeud *constante_etendue(long double x);
static Type *complexe_de(Type *base), *reel_commun(Type *a, Type *b);
static Noeud *converti_complexe(Noeud *n, Type *t), *operation_complexe(int g, Noeud *a, Noeud *b, Mot *m), *egalite_complexe(int g, Noeud *a, Noeud *b, Mot *m);
static void evalue_complexe(Noeud *n, long double *re, long double *im);
static Noeud *fabrique_complexe(Type *t, Noeud *re, Noeud *im);
static int avec_etendu(Type *t), que_des_etendus(Type *t);
static Type *nom_de_type(void), *atomique(Type *t, Mot *m);
static int est_type(Mot *m);
static Var *chaine_anonyme(const char *octets, int n);
static Noeud *dereference(Noeud *a, Mot *m);
static Noeud *litteral_compose(Type *t);

/* ---------- conversions de types ---------- */
static Type *promu(Type *t) { return entier(t) && t->taille < 4 ? &t_int : t; }
/* promotion des arguments sans prototype ou variables : float devient double */
static Type *promu_argument(Type *t) { return reel(t) && t->taille == 4 ? &t_double : promu(t); }
static Type *commun(Type *a, Type *b, Mot *m)
{
    if (a->complexe || b->complexe) {
        if (a->k == K_PTR || b->k == K_PTR) ERR_MOT(m, "operation impossible entre un pointeur et un complexe");
        return complexe_de(reel_commun(a, b));
    }
    if (reel(a) || reel(b)) {                           /* conversions arithmetiques usuelles */
        if (a->k == K_PTR || b->k == K_PTR) ERR_MOT(m, "operation impossible entre un pointeur et un nombre a virgule");
        if (etendu(a) || etendu(b)) return &t_ldouble;
        return (reel(a) && a->taille == 8) || (reel(b) && b->taille == 8) ? &t_double : &t_float;
    }
    a = promu(a); b = promu(b);
    if (a->taille != b->taille) return a->taille > b->taille ? a : b;
    if (a->uns != b->uns) return a->uns ? a : b;
    if (b == &t_llong || b == &t_ullong) return b;
    return a == &t_enum ? b : a;
}
static Noeud *converti(Noeud *n, Type *t)
{
    if (t->complexe || n->type->complexe) return converti_complexe(n, t);
    if ((reel(t) && n->type->k == K_PTR) || (t->k == K_PTR && reel(n->type))) ERR_MOT(n->mot, "conversion impossible entre un pointeur et un nombre a virgule");
    Noeud *c = noeud(N_CONVERSION); c->mot = n->mot; c->g = n; c->type = nu(t); return c;
}
/* un tableau ou une fonction employes comme valeur deviennent des pointeurs */
/* le champ de bits que designe ou modifie n, sinon NULL */
static Membre *champ(Noeud *n) { return n->genre == N_MEMBRE && n->membre->largeur ? n->membre : NULL; }
static int champ_non_signe(Membre *m) { return m->type->uns || nu(m->type) == &t_enum; }
static Noeud *valeur(Noeud *n)
{
    Membre *b = champ(n);
    if (!b && (n->genre == N_AFFECTE || n->genre == N_COMPOSE || n->genre == N_POSTINC)) b = champ(n->g);
    if (b && b->largeur < 32 && n->type != &t_int) return converti(n, &t_int);
    if (n->type->k == K_TABLEAU) { Noeud *a = noeud(N_ADRESSE); a->g = n; a->type = pointeur(n->type->base); return a; }
    if (n->type->k == K_FONCTION) { Noeud *a = noeud(N_ADRESSE); a->g = n; a->type = pointeur(n->type); return a; }
    n->type = nu(n->type);
    return n;
}
static void exige_scalaire(Noeud *n)
{
    if (!scalaire(n->type) && !n->type->complexe) ERR_MOT(n->mot, "valeur scalaire attendue");
}
static void exige_entier(Noeud *n)
{
    exige_scalaire(n);
    if (reel(n->type) || n->type->complexe) ERR_MOT(n->mot, "valeur entiere attendue, et non un nombre a virgule");
}
static void modifiable(Noeud *n)
{
    if (!(n->genre == N_VAR || n->genre == N_LITTERAL || n->genre == N_DEREF || n->genre == N_MEMBRE) || n->type->k == K_TABLEAU || n->type->k == K_FONCTION)
        ERR_MOT(n->mot, "on ne peut pas affecter cette expression");
}
/* la taille d'un objet de type t, comme expression */
static Noeud *taille_exp(Type *t)
{
    if (!t->var || t->k != K_TABLEAU) return constante(t->taille, &t_long);
    if (t->cache) { Noeud *n = noeud(N_TAILLE); n->type = &t_long; n->vt = t; return n; }
    return binaire(N_MUL, t->ne ? t->ne : constante(t->n, &t_long), taille_exp(t->base), &t_long);
}
static int est_constante(Noeud *n)
{
    if (n->genre == N_NUM) return 1;
    if (n->genre == N_CONVERSION || n->genre == N_NEG || n->genre == N_COMPL || n->genre == N_NON) return est_constante(n->g);
    if (n->genre == N_COND) return est_constante(n->c) && est_constante(n->g) && est_constante(n->d);
    if (n->genre >= N_ADD && n->genre <= N_OULOG) return est_constante(n->g) && est_constante(n->d);
    return 0;
}
static Type *atomique(Type *t, Mot *m)
{
    if (!scalaire(t) || etendu(t)) ERR_MOT(m, "c17 ne compile _Atomic que pour les entiers, les nombres a virgule et les pointeurs");
    return qualifie(t, Q_ATOMIC);
}
static Noeud *addition(Noeud *a, Noeud *b, int moins, Mot *m)
{
    a = valeur(a); b = valeur(b);
    exige_scalaire(a); exige_scalaire(b);
    if (a->type->complexe || b->type->complexe) return operation_complexe(moins ? N_SUB : N_ADD, a, b, m);
    if (a->type->k == K_PTR && b->type->k == K_PTR) {
        if (!moins) ERR_MOT(m, "addition de deux pointeurs");
        Noeud *d = binaire(N_SUB, a, b, &t_long);
        return binaire(N_DIV, d, taille_exp(a->type->base), &t_long);
    }
    if (b->type->k == K_PTR) { if (moins) ERR_MOT(m, "soustraction d'un pointeur a un entier"); Noeud *x = a; a = b; b = x; }
    if (a->type->k == K_PTR) {
        exige_entier(b);
        Noeud *k = binaire(N_MUL, converti(b, &t_long), taille_exp(a->type->base), &t_long);
        return binaire(moins ? N_SUB : N_ADD, a, k, a->type);
    }
    Type *t = commun(a->type, b->type, m);
    return binaire(moins ? N_SUB : N_ADD, converti(a, t), converti(b, t), t);
}
static Noeud *arithmetique(int g, Noeud *a, Noeud *b, Mot *m)
{
    a = valeur(a); b = valeur(b);
    exige_scalaire(a); exige_scalaire(b);
    if (g == N_MOD || g == N_ET || g == N_OU || g == N_XOR || g == N_DECG || g == N_DECD) { exige_entier(a); exige_entier(b); }
    if (a->type->complexe || b->type->complexe) return operation_complexe(g, a, b, m);
    if (g == N_DECG || g == N_DECD) { Type *t = promu(a->type); return binaire(g, converti(a, t), b, t); }
    Type *t = commun(a->type, b->type, m);
    return binaire(g, converti(a, t), converti(b, t), t);
}
static Noeud *comparaison(int g, Noeud *a, Noeud *b, Mot *m)
{
    a = valeur(a); b = valeur(b);
    exige_scalaire(a); exige_scalaire(b);
    if (a->type->complexe || b->type->complexe) return egalite_complexe(g, a, b, m);
    Type *t = a->type->k == K_PTR ? a->type : b->type->k == K_PTR ? b->type : commun(a->type, b->type, m);
    Noeud *n = binaire(g, converti(a, t), converti(b, t), &t_int);
    n->op = t->uns;
    return n;
}
/* une condition : un nombre a virgule est compare a zero */
static Noeud *booleen(Noeud *n)
{
    n = valeur(n);
    exige_scalaire(n);
    return reel(n->type) || n->type->complexe ? comparaison(N_NE, n, constante(0, &t_int), n->mot) : n;
}
static Noeud *affecte(Noeud *a, Noeud *b, Mot *m)
{
    modifiable(a);
    b = valeur(b);
    if (a->type->complexe) { exige_scalaire(b); b = converti(b, a->type); }
    else if (a->type->k == K_STRUCT) {
        if (nu(b->type) != nu(a->type)) ERR_MOT(m, "structures de types differents");
    } else {
        exige_scalaire(a); exige_scalaire(b);
        b = converti(b, a->type);
    }
    return binaire(N_AFFECTE, a, b, nu(a->type));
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
    long bits = 0, max = 0;                    /* position et taille, en bits */
    int al = 1;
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
            long largeur = -1;
            if (accepte(":")) {
                if (mt->qual & Q_ATOMIC) ERR_MOT(mot, "champ de bits _Atomic non compile par c17");
                if (!entier(mt)) ERR_MOT(mot, "champ de bits non entier");
                largeur = constante_entiere();
                if (largeur < 0 || largeur > (mt->k == K_BOOL ? 1 : 8 * mt->taille) || (!largeur && n)) ERR_MOT(mot, "largeur de champ de bits incorrecte");
            }
            int force = 0;
            accepte_attributs(&force);
            if (mt->k == K_STRUCT && !mt->complet) ERR_MOT(mot, "membre de type incomplet");
            int a = force > mt->align ? force : mt->align;
            Membre *m = zalloc(sizeof *m);
            m->nom = n; m->type = mt;
            if (largeur >= 0) {                 /* un champ ne chevauche pas deux unites de son type */
                long unite = 8 * mt->taille;
                if (est_union) bits = 0;
                if (!largeur || bits / unite != (bits + largeur - 1) / unite) bits = (bits + unite - 1) / unite * unite;
                m->offset = bits / unite * mt->taille; m->bit = bits % unite; m->largeur = largeur;
                bits += largeur;
                if (bits > max) max = bits;
                if (!n) continue;               /* sans nom : de la place seulement */
                if (a > al) al = a;
            } else {
                if (a > al) al = a;
                long pos = est_union ? 0 : ((bits + 7) / 8 + a - 1) / a * a;
                m->offset = pos; bits = 8 * (pos + mt->taille);
                if (bits > max) max = bits;
            }
            f = f->s = m;
        }
        if (premier) {                                  /* struct ou union sans nom, comme membre */
            if (base->k != K_STRUCT) continue;
            Membre *m = zalloc(sizeof *m);
            m->type = base;
            if (base->align > al) al = base->align;
            long pos = est_union ? 0 : ((bits + 7) / 8 + base->align - 1) / base->align * base->align;
            m->offset = pos; bits = 8 * (pos + base->taille);
            if (bits > max) max = bits;
            f = f->s = m;
        }
    }
    int force = 0;
    accepte_attributs(&force);
    if (force > al) al = force;
    t->membres = tete.s; t->align = al; t->taille = ((max + 7) / 8 + al - 1) / al * al; t->complet = 1;
    recopie_qualifies(t);
    return t;
}
