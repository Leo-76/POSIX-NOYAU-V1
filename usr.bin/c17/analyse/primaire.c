/* les fonctions integrees dont <math.h> a besoin ; NULL si le nom n'en est pas une */
static Noeud *argument_reel(void)
{
    Noeud *a = valeur(affectation());
    exige_scalaire(a);
    return reel(a->type) ? a : converti(a, &t_double);
}
static Noeud *classe(int quoi, Noeud *a)
{
    Noeud *n = noeud(N_CLASSE);
    n->op = quoi; n->g = a; n->type = &t_int;
    return n;
}
static Noeud *integree(const char *nom)
{
    static const char *classes[] = { "isnan", "isinf", "isfinite", "isnormal", "signbit" };
    static const struct { const char *nom; int genre, inverse, calme; } comparaisons[] = { { "isgreater", N_LT, 1, 1 },
        { "isgreaterequal", N_LE, 1, 1 }, { "isless", N_LT, 0, 1 }, { "islessequal", N_LE, 0, 1 }, { "islessgreater", N_NE, 0, 2 } };
    if (strncmp(nom, "__builtin_", 10)) return NULL;
    nom += 10;
    Noeud *x = NULL;
    if (!strcmp(nom, "huge_val") || !strcmp(nom, "inf")) { exige("("); exige(")"); return constante(bits_reels(&t_double, __builtin_inf()), &t_double); }
    if (!strcmp(nom, "huge_valf") || !strcmp(nom, "inff")) { exige("("); exige(")"); return constante(bits_reels(&t_float, __builtin_inf()), &t_float); }
    if (!strcmp(nom, "huge_vall") || !strcmp(nom, "infl")) { exige("("); exige(")"); return constante_etendue(__builtin_infl()); }
    if (!strcmp(nom, "nanl")) { exige("("); affectation(); exige(")"); return constante_etendue(__builtin_nanl("")); }
    if (!strcmp(nom, "nan") || !strcmp(nom, "nanf")) {
        Type *t = nom[3] ? &t_float : &t_double;
        exige("("); affectation(); exige(")");
        return constante(t->taille == 4 ? 0x7fc00000L : 0x7ff8000000000000L, t);
    }
    for (int i = 0; i < 5; i++) if (!strcmp(nom, classes[i])) { exige("("); x = classe(i, argument_reel()); exige(")"); return x; }
    for (int i = 0; i < 5; i++) if (!strcmp(nom, comparaisons[i].nom)) {
        Mot *m = mot;
        exige("(");
        Noeud *a = argument_reel(); exige(",");
        Noeud *b = argument_reel(); exige(")");
        x = comparaisons[i].inverse ? comparaison(comparaisons[i].genre, b, a, m) : comparaison(comparaisons[i].genre, a, b, m);
        x->val = comparaisons[i].calme;
        return x;
    }
    if (!strcmp(nom, "complex")) {
        exige("(");
        Noeud *a = valeur(affectation()); exige(",");
        Noeud *b = valeur(affectation()); exige(")");
        if (!reel(a->type) || !reel(b->type)) ERR_MOT(a->mot, "CMPLX demande deux nombres a virgule");
        return fabrique_complexe(complexe_de(reel_commun(a->type, b->type)), a, b);
    }
    if (!strcmp(nom, "isunordered")) {
        exige("(");
        Noeud *a = classe(0, argument_reel()); exige(",");
        Noeud *b = classe(0, argument_reel()); exige(")");
        return binaire(N_OU, a, b, &t_int);
    }
    if (!strcmp(nom, "fpclassify")) {          /* nan, infini, normal, sous-normal, zero, valeur */
        long *v = zalloc(5 * sizeof *v);
        exige("(");
        for (int i = 0; i < 5; i++) { v[i] = constante_entiere(); exige(","); }
        x = classe(5, argument_reel());
        exige(")");
        x->nom = (char *)v;
        return x;
    }
    return NULL;
}
/* _Generic : les types sont compatibles s'ils ont la meme forme */
static int compatibles(Type *a, Type *b)
{
    if (a->qual != b->qual) return 0;
    a = nu(a); b = nu(b);
    if (a == &t_enum) a = &t_uint;
    if (b == &t_enum) b = &t_uint;
    if (a == b) return 1;
    if (a->k != b->k || (a->k != K_PTR && a->k != K_TABLEAU && a->k != K_FONCTION)) return 0;
    if (a->k == K_TABLEAU && !a->var && !b->var && a->n >= 0 && b->n >= 0 && a->n != b->n) return 0;
    if (a->k == K_FONCTION) {
        if (a->nparams != b->nparams || a->variadique != b->variadique) return 0;
        for (int i = 0; i < a->nparams; i++) if (!compatibles(nu(a->params[i]), nu(b->params[i]))) return 0;
    }
    return compatibles(a->base, b->base);
}
static Noeud *generique(Mot *m)
{
    exige("(");
    Type *t = valeur(affectation())->type;
    Noeud *choisi = NULL, *defaut = NULL;
    while (accepte(",")) {
        int par_defaut = accepte("default");
        Type *a = par_defaut ? NULL : nom_de_type();
        exige(":");
        Noeud *e = affectation();
        if (par_defaut) defaut = e;
        else if (compatibles(t, a)) choisi = e;
    }
    exige(")");
    if (!choisi && !(choisi = defaut)) ERR_MOT(m, "_Generic : aucun type ne convient");
    return choisi;
}
/* les operations atomiques de <stdatomic.h> ; l'ordre memoire demande est lu puis ignore, x86 et les
   instructions verrouillees donnant l'ordre le plus fort */
static void ordres(void) { while (accepte(",")) affectation(); exige(")"); }
static Noeud *cible_atomique(Mot *m)
{
    Noeud *p = valeur(affectation());
    if (p->type->k != K_PTR) ERR_MOT(m, "pointeur attendu");
    Noeud *n = dereference(p, m);
    n->type = atomique(n->type, m);
    return n;
}
static Noeud *integree_atomique(Mot *m)
{
    const char *nom = m->t;
    static const struct { const char *nom; int op; } calculs[] = { { "add", N_ADD }, { "sub", N_SUB }, { "or", N_OU }, { "and", N_ET }, { "xor", N_XOR } };
    int c11 = !strncmp(nom, "__c11_atomic_fetch_", 19);          /* le pas d'un pointeur est alors l'element */
    if (!strcmp(nom, "__atomic_thread_fence") || !strcmp(nom, "__atomic_signal_fence")) {
        exige("("); affectation(); exige(")");
        Noeud *n = noeud(N_BARRIERE);
        n->val = nom[9] == 't'; n->type = &t_void;
        return n;
    }
    if (c11 || !strncmp(nom, "__atomic_fetch_", 15)) {
        const char *op = nom + (c11 ? 19 : 15);
        for (int i = 0; i < 5; i++) if (!strcmp(op, calculs[i].nom)) {
            exige("(");
            Noeud *a = cible_atomique(m); exige(",");
            Noeud *b = valeur(affectation()); exige_scalaire(b);
            ordres();
            Noeud *n = noeud(N_COMPOSE);
            n->g = a; n->op = calculs[i].op; n->type = nu(a->type); n->val = 1;          /* rend l'ancienne valeur */
            Type *t = a->type->k == K_PTR ? &t_long : commun(nu(a->type), b->type, m);
            b = converti(b, t);
            if (c11 && a->type->k == K_PTR) b = binaire(N_MUL, b, taille_exp(a->type->base), t);
            n->d = b; n->c = constante(0, t);
            return n;
        }
        return NULL;
    }
    if (!strcmp(nom, "__atomic_load_n")) { exige("("); Noeud *a = cible_atomique(m); ordres(); return a; }
    if (!strcmp(nom, "__atomic_store_n") || !strcmp(nom, "__atomic_exchange_n")) {
        exige("(");
        Noeud *a = cible_atomique(m); exige(",");
        Noeud *n = affecte(a, affectation(), m);
        ordres();
        if (nom[9] == 'e') n->genre = N_ECHANGE; else n->type = &t_void;
        return n;
    }
    if (!strcmp(nom, "__atomic_compare_exchange_n")) {
        exige("(");
        Noeud *n = noeud(N_CAS_ATOMIQUE);
        Noeud *a = cible_atomique(m); exige(",");
        n->g = a;
        n->d = valeur(affectation()); exige(",");
        if (n->d->type->k != K_PTR) ERR_MOT(m, "pointeur vers la valeur attendue");
        n->c = converti(valeur(affectation()), a->type);
        ordres();
        n->type = &t_bool;
        return n;
    }
    return NULL;
}
/* __builtin_tgmath(fonctions reelles float, double, long double [, les complexes], arguments) : la fonction
   suit le type le plus large des arguments generiques, un entier comptant pour un double */
static Noeud *generique_maths(Mot *m)
{
    Noeud *f[6], *args[4];
    int nf = 0, na = 0;
    exige("(");
    do {
        Noeud *e = affectation();
        if (e->type->k == K_FONCTION && !na && nf < 6) f[nf++] = e;
        else if (na < 4) args[na++] = valeur(e);
        else ERR_MOT(m, "__builtin_tgmath : trop d'arguments");
    } while (accepte(","));
    exige(")");
    if ((nf != 3 && nf != 6) || !na || f[1]->type->nparams != na) ERR_MOT(m, "__builtin_tgmath mal employe");
    Type *modele = f[1]->type;
    int rang = 0, complexe = 0;
    for (int i = 0; i < na; i++) {
        Type *p = modele->params[i], *a = args[i]->type;
        if (!reel(p) && !p->complexe) continue;
        exige_scalaire(args[i]);
        Type *r = a->complexe ? a->complexe : reel(a) ? a : &t_double;
        int k = rang_de(r);
        if (k > rang) rang = k;
        if (a->complexe) complexe = 1;
    }
    if (complexe && nf == 3 && !modele->params[0]->complexe) ERR_MOT(m, "pas de forme complexe pour cette fonction");
    Noeud *cible = valeur(f[rang + (complexe && nf == 6 ? 3 : 0)]);
    Type *tf = cible->type->base;
    Noeud *x = noeud(N_APPEL);
    x->mot = m; x->g = cible; x->type = nu(tf->base); x->val = na;
    for (int i = na - 1; i >= 0; i--) {
        Noeud *a = converti(args[i], tf->params[i]);
        a->suite = x->args; x->args = a;
    }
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
        else { Noeud *x = unaire(); if (champ(x)) ERR_MOT(m, "taille d'un champ de bits"); t = x->type; }
        if ((t->k == K_STRUCT && !t->complet) || (t->k == K_TABLEAU && t->n < 0)) ERR_MOT(m, "taille d'un type incomplet");
        if (!al && t->var && t->k == K_TABLEAU) return converti(taille_exp(t), &t_ulong);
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
        n->type = nu(nom_de_type()); exige(")");
        if (!scalaire(n->type) && n->type->k != K_STRUCT) ERR_MOT(m, "va_arg : type non compile par c17");
        return n;
    }
    if (m->genre != T_IDENT) ERR_MOT(m, "expression attendue avant « %s »", m->t);
    avance();
    if (!strcmp(m->t, "_Generic")) return generique(m);
    if (!strcmp(m->t, "__builtin_tgmath")) return generique_maths(m);
    if (!strcmp(m->t, "__func__")) {
        Var *v = chaine_anonyme(nom_fonction, (int)strlen(nom_fonction) + 1);
        Noeud *x = noeud(N_VAR);
        x->var = v; x->type = v->type;
        return x;
    }
    Var *v = cherche_var(m->t);
    if (!v) {
        Noeud *f = integree(m->t);
        if (f) return f;
        if (!strncmp(m->t, "__atomic_", 9) || !strncmp(m->t, "__c11_atomic_", 13)) if ((f = integree_atomique(m))) return f;
        if (!est(mot, "(")) ERR_MOT(m, "nom non declare : %s", m->t);
        ERR_MOT(m, "fonction non declaree : %s", m->t);
    }
    if (v->enum_) return constante(v->valeur, &t_int);
    if (v->typedef_) ERR_MOT(m, "type employe comme valeur : %s", m->t);
    Noeud *n = noeud(N_VAR);
    n->var = v; n->type = v->type; n->mot = m;
    return n;
}
