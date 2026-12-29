static Type *declarateur(Type *t, char **nom)
{
    accepte_attributs(NULL);
    while (accepte("*")) {
        t = pointeur(t);
        for (;;) {
            if (accepte("const")) t = qualifie(t, Q_CONST);
            else if (accepte("volatile")) t = qualifie(t, Q_VOLATILE);
            else if (accepte("_Atomic")) t = atomique(t, mot);
            else if (!accepte("restrict") && !accepte_attributs(NULL)) break;
        }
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
static long bits_reels(Type *t, double x);
static Noeud *constante_etendue(long double x)
{
    Noeud *n = constante(0, &t_ldouble);
    n->ld = x;
    return n;
}
static Noeud *litteral_nombre(void)
{
    const char *s = mot->t;
    if (strpbrk(s, "ij")) {          /* constante imaginaire : 1.0iF */
        char *sans = copie(s, strlen(s)), *i = strpbrk(sans, "ij");
        memmove(i, i + 1, strlen(i));
        mot->t = sans;
        Noeud *v = litteral_nombre();
        Type *r = reel(v->type) ? v->type : &t_double;
        return fabrique_complexe(complexe_de(r), constante(0, &t_int), v);
    }
    int hexa = s[0] == '0' && (s[1] | 32) == 'x';
    if (strchr(s, '.') || (!hexa && strpbrk(s, "eE")) || (hexa && strpbrk(s, "pP"))) {
        char *fin;
        double d = strtod(s, &fin);
        Type *t = &t_double;
        if ((*fin | 32) == 'f') { d = strtof(s, NULL); t = &t_float; fin++; }
        else if ((*fin | 32) == 'l') {
            if (fin[1]) ERR_MOT(mot, "nombre incorrect : %s", s);
            Noeud *n = constante_etendue(strtold(s, NULL));
            avance();
            return n;
        }
        if (*fin) ERR_MOT(mot, "nombre incorrect : %s", s);
        avance();
        return constante(bits_reels(t, d), t);
    }
    char *f;
    unsigned long v = strtoul(s, &f, 0);
    if ((s[0] == '0' && (s[1] | 32) == 'b')) v = strtoul(s + 2, &f, 2);
    int u = 0, l = 0;
    for (; *f; f++) if ((*f | 32) == 'u') u = 1; else if ((*f | 32) == 'l') l++; else ERR_MOT(mot, "nombre incorrect : %s", s);
    int decimal = s[0] != '0';
    Type *t;
    if (l > 1) t = u || v >> 63 ? &t_ullong : &t_llong;
    else if (l) t = u || v >> 63 ? &t_ulong : &t_long;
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
    n->g = g; n->membre = x; n->val = d; n->type = qualifie(x->type, g->type->qual);
    return n;
}
static int avec_etendu(Type *t)
{
    if (t->k == K_TABLEAU) return avec_etendu(t->base);
    if (t->k != K_STRUCT) return etendu(t);
    for (Membre *m = t->membres; m; m = m->s) if (avec_etendu(m->type)) return 1;
    return 0;
}
static int que_des_etendus(Type *t)
{
    if (t->k == K_TABLEAU) return que_des_etendus(t->base);
    if (t->k != K_STRUCT) return etendu(t);
    for (Membre *m = t->membres; m; m = m->s) if (!que_des_etendus(m->type)) return 0;
    return 1;
}
static Noeud *appel(Noeud *f)
{
    Mot *m = mot;
    Noeud *cible = valeur(f);
    if (cible->type->k != K_PTR || cible->type->base->k != K_FONCTION) ERR_MOT(m, "ce n'est pas une fonction");
    Type *tf = cible->type->base;
    Noeud *args[64];
    int n = 0;
    while (!accepte(")")) {
        if (n) exige(",");
        if (n >= 64) ERR_MOT(m, "trop d'arguments");
        Noeud *a = valeur(affectation());
        if (n >= tf->nparams && !tf->variadique) ERR_MOT(m, "trop d'arguments");
        if (n < tf->nparams && (nu(tf->params[n])->complexe || a->type->complexe)) { exige_scalaire(a); a = converti(a, tf->params[n]); }
        else if (a->type->k == K_STRUCT) {
            if (a->type->taille == 16 && avec_etendu(a->type) && !que_des_etendus(a->type)) ERR_MOT(a->mot, "union avec long double par valeur : non compilee par c17");
            if (n < tf->nparams && a->type != nu(tf->params[n])) ERR_MOT(a->mot, "structures de types differents");
        } else {
            exige_scalaire(a);
            a = converti(a, n < tf->nparams ? tf->params[n] : promu_argument(a->type));
        }
        args[n++] = a;
    }
    if (n < tf->nparams) ERR_MOT(m, "pas assez d'arguments");
    Noeud *x = noeud(N_APPEL);
    x->mot = m; x->g = cible; x->type = nu(tf->base); x->val = n;
    x->args = NULL;
    for (int i = n - 1; i >= 0; i--) { args[i]->suite = x->args; x->args = args[i]; }
    return x;
}
