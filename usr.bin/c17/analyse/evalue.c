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
/* les bits d'un nombre a virgule de type t */
static long bits_reels(Type *t, double x)
{
    long v = 0;
    if (t->taille == 4) { float f = (float)x; memcpy(&v, &f, 4); }
    else memcpy(&v, &x, 8);
    return v;
}
static double reel_de(Type *t, long v)
{
    if (t->taille == 4) { float f; memcpy(&f, &v, 4); return f; }
    double x; memcpy(&x, &v, 8); return x;
}
/* valeur d'une expression constante, en virgule */
static double evalue_reel(Noeud *n)
{
    double r = 0;
    if (!reel(n->type)) {
        long v = evalue(n, NULL);
        return n->type->uns && n->type->taille == 8 ? (double)(unsigned long)v : (double)v;
    }
    switch (n->genre) {
    case N_NUM: return reel_de(n->type, n->val);
    case N_CONVERSION:
        if (!reel(n->g->type) && n->type->taille == 4) {          /* un seul arrondi */
            long v = evalue(n->g, NULL);
            return n->g->type->uns && n->g->type->taille == 8 ? (float)(unsigned long)v : (float)v;
        }
        r = evalue_reel(n->g); break;
    case N_NEG: return -evalue_reel(n->g);
    case N_COND: r = evalue(n->c, NULL) ? evalue_reel(n->g) : evalue_reel(n->d); break;
    case N_VIRGULE: r = evalue_reel(n->d); break;
    case N_ADD: r = evalue_reel(n->g) + evalue_reel(n->d); break;
    case N_SUB: r = evalue_reel(n->g) - evalue_reel(n->d); break;
    case N_MUL: r = evalue_reel(n->g) * evalue_reel(n->d); break;
    case N_DIV: r = evalue_reel(n->g) / evalue_reel(n->d); break;
    default: ERR_MOT(n->mot, "%s", message_constante);
    }
    return n->type->taille == 4 ? (float)r : r;
}
static long adresse_de(Noeud *n, Var **sym)
{
    if (n->genre == N_VAR && !n->var->local && !n->var->tls && sym) { *sym = n->var; return 0; }
    if (n->genre == N_MEMBRE) return adresse_de(n->g, sym) + n->val;
    if (n->genre == N_DEREF) return evalue(n->g, sym);
    ERR_MOT(n->mot, "%s", message_constante);
    return 0;
}
static long evalue(Noeud *n, Var **sym)
{
    long a, b;
    if (reel(n->type)) return bits_reels(n->type, evalue_reel(n));
    if (n->genre >= N_EQ && n->genre <= N_LE && reel(n->g->type)) {
        double x = evalue_reel(n->g), y = evalue_reel(n->d);
        return n->genre == N_EQ ? x == y : n->genre == N_NE ? x != y : n->genre == N_LT ? x < y : x <= y;
    }
    if (n->genre == N_CONVERSION && n->type->k != K_VOID && reel(n->g->type)) {
        double x = evalue_reel(n->g);
        if (n->type->k == K_BOOL) return x != 0;
        return n->type->uns && n->type->taille == 8 ? (long)(unsigned long)x : tronque((long)x, n->type);
    }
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
    case N_VAR: if ((n->type->k == K_TABLEAU || n->type->k == K_FONCTION) && sym && !n->var->local && !n->var->tls) { *sym = n->var; return 0; } break;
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
    if (reel(n->type)) ERR_MOT(n->mot, "constante entiere attendue");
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
