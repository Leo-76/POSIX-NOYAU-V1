static struct nd *alternative(struct analyse *a, int profondeur);
static int fin_branche(struct analyse *a, int profondeur)
{
    if (!*a->p) return 1;
    if (a->ere) return *a->p == '|' || (*a->p == ')' && profondeur);
    return a->p[0] == '\\' && a->p[1] == ')';
}
static struct nd *atome(struct analyse *a, int profondeur, int debut)
{
    const char *p = a->p;
    int c = (unsigned char)*p;
    if (c == '.') { a->p++; return nouveau(a, N_TOUT); }
    if (c == '[') { a->p++; return crochets(a); }
    if (c == '^' && (a->ere || debut)) { a->p++; return nouveau(a, N_DEBUT); }
    if (c == '$' && (a->ere || !p[1] || (p[1] == '\\' && p[2] == ')'))) { a->p++; return nouveau(a, N_FIN); }
    if (a->ere ? c == '(' : c == '\\' && p[1] == '(') {
        a->p += a->ere ? 1 : 2;
        struct nd *g = nouveau(a, N_GROUPE);
        if (!g) return NULL;
        g->groupe = ++a->ngroupes;
        g->fils = alternative(a, profondeur + 1);
        if (a->ere ? *a->p != ')' : !(a->p[0] == '\\' && a->p[1] == ')')) { a->erreur = REG_EPAREN; return g; }
        a->p += a->ere ? 1 : 2;
        return g;
    }
    if (a->ere && (c == '*' || c == '+' || c == '?' || c == '{')) { a->erreur = REG_BADRPT; return NULL; }
    if (c == '\\') {
        c = (unsigned char)p[1];
        if (!c) { a->erreur = REG_EESCAPE; return NULL; }
        a->p += 2;
        if (!a->ere && c == ')') { a->erreur = REG_EPAREN; return NULL; }
        if (c >= '1' && c <= '9') {
            if (c - '0' > a->ngroupes) a->erreur = REG_ESUBREG;
            struct nd *r = nouveau(a, N_REF);
            if (r) r->groupe = c - '0';
            return r;
        }
        if (c == 'n') c = '\n'; else if (c == 't') c = '\t';
    } else a->p++;
    struct nd *n = nouveau(a, N_CAR);
    if (n) n->c = c;
    return n;
}
