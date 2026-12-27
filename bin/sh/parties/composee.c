static int voir(struct entree *e) { if (!e->avance) { e->jeton = lit_jeton(e); e->avance = 1; } return e->jeton; }
static void prend(struct entree *e) { voir(e); e->avance = 0; }
static int est(struct entree *e, const char *m) { return voir(e) == T_MOT && !strcmp(e->mot, m); }
static void sauts(struct entree *e) { while (voir(e) == T_NL) prend(e); }
static void attend(struct entree *e, const char *m)
{
    if (est(e, m)) prend(e);
    else { char t[64]; snprintf(t, sizeof t, "\"%s\" attendu", m); erreur(e, t); }
}
static struct noeud *noeud(int type, struct noeud *a, struct noeud *b) { struct noeud *n = alloue(sizeof *n); n->type = type; n->a = a; n->b = b; return n; }

static struct noeud *liste_cmd(struct entree *e);
static struct noeud *commande(struct entree *e);

static int redirection(struct entree *e, struct noeud *n)
{
    if (voir(e) != T_REDIR) return 0;
    struct redir *r = alloue(sizeof *r), **p = &n->redirs;
    r->type = e->redir;
    r->fd = e->redir_fd >= 0 ? e->redir_fd : r->type == R_LIRE || r->type == R_DOC || r->type == R_DUP_ENTREE || r->type == R_LIRE_ECRIRE ? 0 : 1;
    prend(e);
    int sans_tab = r->type == R_DOC && car(e) == '-';
    if (sans_tab) e->pos++;
    if (voir(e) != T_MOT) { erreur(e, "redirection sans fichier"); return 0; }
    r->mot = e->mot; prend(e);
    if (r->type == R_DOC) {
        char *d = r->mot, *s = r->mot;
        for (; *s; s++) if (*s == '\'' || *s == '"' || *s == '\\') r->cite = 1; else *d++ = *s;
        *d = 0;
        if (e->ndocs < 16) { e->sans_tab[e->ndocs] = sans_tab; e->docs[e->ndocs++] = r; }
    }
    while (*p) p = &(*p)->suiv;
    *p = r;
    return 1;
}
static struct noeud *si(struct entree *e)
{
    struct noeud *n = noeud(N_SI, liste_cmd(e), NULL);
    attend(e, "then");
    n->b = liste_cmd(e);
    if (est(e, "elif")) { prend(e); n->c = si(e); return n; }
    if (est(e, "else")) { prend(e); n->c = liste_cmd(e); }
    attend(e, "fi");
    return n;
}
static struct noeud *composee(struct entree *e)
{
    struct noeud *n;
    if (voir(e) == T_PO) {
        prend(e); n = noeud(N_SOUS, liste_cmd(e), NULL);
        if (voir(e) != T_PF) erreur(e, "\")\" attendu"); else prend(e);
        return n;
    }
    if (est(e, "{")) { prend(e); n = noeud(N_GROUPE, liste_cmd(e), NULL); attend(e, "}"); return n; }
    if (est(e, "if")) { prend(e); return si(e); }
    if (est(e, "while") || est(e, "until")) {
        n = noeud(e->mot[0] == 'w' ? N_TANT : N_JUSQUA, NULL, NULL); prend(e);
        n->a = liste_cmd(e); attend(e, "do"); n->b = liste_cmd(e); attend(e, "done");
        return n;
    }
    if (est(e, "for")) {
        prend(e); n = noeud(N_POUR, NULL, NULL);
        if (voir(e) != T_MOT) { erreur(e, "nom attendu apres for"); return n; }
        n->nom = e->mot; prend(e); sauts(e);
        if (est(e, "in")) { prend(e); while (voir(e) == T_MOT) { pousse(&n->mots, e->mot); prend(e); } }
        else n->sans_in = 1;
        if (voir(e) == T_PV) prend(e);
        sauts(e); attend(e, "do"); n->b = liste_cmd(e); attend(e, "done");
        return n;
    }
    if (est(e, "case")) {
        prend(e); n = noeud(N_CAS, NULL, NULL);
        if (voir(e) != T_MOT) { erreur(e, "mot attendu apres case"); return n; }
        n->nom = e->mot; prend(e); sauts(e); attend(e, "in"); sauts(e);
        struct cas **p = &n->cas;
        while (!e->erreur && !est(e, "esac")) {
            struct cas *k = alloue(sizeof *k);
            if (voir(e) == T_PO) prend(e);
            for (;;) {
                if (voir(e) != T_MOT) { erreur(e, "motif attendu"); return n; }
                pousse(&k->motifs, e->mot); prend(e);
                if (voir(e) != T_TUBE) break;
                prend(e);
            }
            if (voir(e) != T_PF) { erreur(e, "\")\" attendu"); return n; }
            prend(e);
            k->corps = liste_cmd(e);
            *p = k; p = &k->suiv;
            if (voir(e) != T_DPV) break;
            prend(e); sauts(e);
        }
        sauts(e); attend(e, "esac");
        return n;
    }
    return NULL;
}
