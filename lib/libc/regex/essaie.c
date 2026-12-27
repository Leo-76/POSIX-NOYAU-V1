/* un groupe contient toujours une liste de branches chainees par alt */
static struct nd *alternative(struct analyse *a, int profondeur)
{
    struct nd *tete = NULL, **fin = &tete;
    for (;;) {
        struct nd *b = nouveau(a, N_FERME);             /* porteur d'une branche */
        if (!b) return tete;
        b->fils = branche(a, profondeur);
        *fin = b; fin = &b->alt;
        if (a->erreur || !a->ere || *a->p != '|') return tete;
        a->p++;
    }
}
/* ---------- recherche ---------- */
struct suite { const struct nd *n; const struct suite *apres; int ferme, repete, fait; const char *depart; };
struct etat { const char *debut; int drapeaux, eflags, pas; regmatch_t g[10]; };
static const char *essaie(struct etat *e, const struct nd *n, const char *s, const struct suite *k);
static const char *continue_(struct etat *e, const char *s, const struct suite *k);
/* une repetition : encore un tour (gourmand), sinon la suite */
static const char *repete(struct etat *e, const struct nd *r, int fait, const char *s, const struct suite *k)
{
    if (++e->pas > 2000000) return NULL;
    if (r->max < 0 || fait < r->max) {
        struct suite k2 = { r, k, 0, 1, fait + 1, s };
        const char *f = essaie(e, r->fils, s, &k2);
        if (f) return f;
    }
    return fait >= r->min ? continue_(e, s, k) : NULL;
}
static const char *continue_(struct etat *e, const char *s, const struct suite *k)
{
    if (!k) return s;
    if (k->ferme) {                             /* fin d'un groupe */
        int g = k->n->groupe; regmatch_t avant = e->g[g < 10 ? g : 0];
        if (g < 10) e->g[g] = (regmatch_t){ k->depart - e->debut, s - e->debut };
        const char *f = essaie(e, k->n->suiv, s, k->apres);
        if (!f && g < 10) e->g[g] = avant;
        return f;
    }
    if (k->repete) {
        if (s == k->depart && k->fait > k->n->min) return NULL;       /* tour vide */
        const struct nd *r = k->n;
        const char *f = NULL;
        if (r->max < 0 || k->fait < r->max) { struct suite k2 = { r, k->apres, 0, 1, k->fait + 1, s }; f = s == k->depart ? NULL : essaie(e, r->fils, s, &k2); }
        return f ? f : k->fait >= r->min ? essaie(e, r->suiv, s, k->apres) : repete(e, r, k->fait, s, k->apres);
    }
    return essaie(e, k->n, s, k->apres);
}
/* essaie de reconnaitre la suite de noeuds n puis k a partir de s ; rend la fin ou NULL */
static const char *essaie(struct etat *e, const struct nd *n, const char *s, const struct suite *k)
{
    for (;; n = n->suiv) {
        if (!n) return continue_(e, s, k);
        int c = (unsigned char)*s;
        switch (n->type) {
        case N_CAR: if (!c || (e->drapeaux & REG_ICASE ? tolower(c) != tolower(n->c) : c != n->c)) return NULL; s++; break;
        case N_TOUT: if (!c || (c == '\n' && (e->drapeaux & REG_NEWLINE))) return NULL; s++; break;
        case N_ENS: if (!c || !(n->ens[c >> 3] & (1 << (c & 7)))) return NULL; s++; break;
        case N_DEBUT: if (!((s == e->debut && !(e->eflags & REG_NOTBOL)) || ((e->drapeaux & REG_NEWLINE) && s > e->debut && s[-1] == '\n'))) return NULL; break;
        case N_FIN: if (!((!c && !(e->eflags & REG_NOTEOL)) || ((e->drapeaux & REG_NEWLINE) && c == '\n'))) return NULL; break;
        case N_REF: {
            regmatch_t m = e->g[n->groupe];
            if (m.rm_so < 0 || strncmp(e->debut + m.rm_so, s, m.rm_eo - m.rm_so)) return NULL;
            s += m.rm_eo - m.rm_so;
            break;
        }
        case N_GROUPE: {
            struct suite ferme = { n, k, 1, 0, 0, s };
            for (const struct nd *b = n->fils; b; b = b->alt) {
                const char *f = essaie(e, b->fils, s, &ferme);
                if (f) return f;
            }
            return NULL;
        }
        case N_REPETE: {
            /* cas courant : repetition d'un seul caractere, sans recursion par tour */
            int t = n->fils->type;
            if (t == N_CAR || t == N_TOUT || t == N_ENS) {
                struct nd un = *n->fils; un.suiv = NULL;
                long nb = 0;
                while ((n->max < 0 || nb < n->max) && essaie(e, &un, s + nb, NULL)) nb++;
                for (; nb >= n->min; nb--) { const char *f = essaie(e, n->suiv, s + nb, k); if (f) return f; }
                return NULL;
            }
            return repete(e, n, 0, s, k);
        }
        default: return NULL;
        }
    }
}
