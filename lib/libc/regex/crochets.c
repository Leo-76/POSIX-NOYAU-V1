enum { N_CAR, N_TOUT, N_ENS, N_DEBUT, N_FIN, N_GROUPE, N_FERME, N_REPETE, N_REF };
struct nd {
    int type, c, groupe, min, max;              /* max < 0 : sans borne */
    unsigned char ens[32];
    struct nd *suiv, *fils, *alt;               /* suite ; contenu d'un groupe ou d'une repetition ; autre branche */
};
struct analyse { const char *p; int ere, icase, erreur, ngroupes; };

static struct nd *nouveau(struct analyse *a, int type)
{
    struct nd *n = calloc(1, sizeof *n);
    if (!n) { a->erreur = REG_ESPACE; return NULL; }
    n->type = type;
    return n;
}
static void met_ens(struct analyse *a, struct nd *n, int c)
{
    n->ens[c >> 3] |= 1 << (c & 7);
    if (a->icase && isalpha(c)) { int d = c ^ 32; n->ens[d >> 3] |= 1 << (d & 7); }
}
static int classe(const char *nom, size_t l, int c)
{
    static const char *const noms[] = { "alpha", "digit", "alnum", "space", "upper", "lower", "punct", "xdigit", "cntrl", "print", "graph", "blank" };
    int i = 0;
    while (i < 12 && !(strlen(noms[i]) == l && !strncmp(noms[i], nom, l))) i++;
    switch (i) {
    case 0: return isalpha(c); case 1: return isdigit(c); case 2: return isalnum(c); case 3: return isspace(c);
    case 4: return isupper(c); case 5: return islower(c); case 6: return ispunct(c); case 7: return isxdigit(c);
    case 8: return iscntrl(c); case 9: return isprint(c); case 10: return isgraph(c); case 11: return c == ' ' || c == '\t';
    }
    return -1;
}
static struct nd *crochets(struct analyse *a)
{
    struct nd *n = nouveau(a, N_ENS);
    if (!n) return NULL;
    int non = *a->p == '^', premier = 1;
    if (non) a->p++;
    while (*a->p && (*a->p != ']' || premier)) {
        premier = 0;
        if (a->p[0] == '[' && a->p[1] == ':') {
            const char *f = strstr(a->p + 2, ":]");
            if (!f || classe(a->p + 2, f - a->p - 2, 'a') < 0) { a->erreur = REG_ECTYPE; return n; }
            for (int c = 1; c < 256; c++) if (classe(a->p + 2, f - a->p - 2, c) > 0) met_ens(a, n, c);
            a->p = f + 2;
            continue;
        }
        int c = (unsigned char)*a->p++;
        if (a->p[0] == '-' && a->p[1] && a->p[1] != ']') {
            int d = (unsigned char)a->p[1]; a->p += 2;
            if (d < c) { a->erreur = REG_ERANGE; return n; }
            for (; c <= d; c++) met_ens(a, n, c);
        } else met_ens(a, n, c);
    }
    if (*a->p != ']') { a->erreur = REG_EBRACK; return n; }
    a->p++;
    if (non) { for (int i = 0; i < 32; i++) n->ens[i] = ~n->ens[i]; n->ens['\n' >> 3] &= ~(1 << ('\n' & 7)); }
    return n;
}
