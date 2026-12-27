/* ---------- execution ---------- */
static int affectation(const char *s)
{
    if (!isalpha(*s) && *s != '_') return 0;
    while (isalnum(*s) || *s == '_') s++;
    return *s == '=';
}
static void affecte(const char *mot, int exporte)
{
    const char *e = strchr(mot, '=');
    char *nom = copie(mot, e - mot), *val = simple(e + 1);
    if (pose_var(nom, val, exporte) && !interactif) quitte(2);
    free(nom); free(val);
}
static void appelle(struct fonction *f, int ac, char **av)
{
    char **ap = params; int an = nparams, boucle = dans_boucle;
    params = av + 1; nparams = ac - 1; dans_fonction++; dans_boucle = 0;
    execute(f->corps);
    retour = 0;
    while (locales && locales->niveau == dans_fonction) {
        struct local *l = locales; locales = l->suiv;
        if (l->existait) pose_var(l->nom, l->val, 0); else retire_var(l->nom);
        free(l->nom); free(l->val); free(l);
    }
    dans_fonction--; dans_boucle = boucle; params = ap; nparams = an;
}
/* commande simple deja dans le processus voulu ; dans_fils : une commande externe remplace le processus */
static void commande_simple(struct noeud *n, int dans_fils)
{
    int k = 0;
    while (k < n->mots.n && affectation(n->mots.v[k])) k++;
    struct liste av = { 0 };
    int substitutions = nsubst;
    for (int i = k; i < n->mots.n; i++) champs(n->mots.v[i], &av);
    if (opt_x && (av.n || k)) {
        dprintf(2, "+");
        for (int i = 0; i < k; i++) dprintf(2, " %s", n->mots.v[i]);
        for (int i = 0; i < av.n; i++) dprintf(2, " %s", av.v[i]);
        dprintf(2, "\n");
    }
    if (!av.n) {
        for (int i = 0; i < k; i++) affecte(n->mots.v[i], 0);
        if (substitutions == nsubst) statut = 0;   /* sinon : celui de $( ) */
        if (n->redirs) { struct sauve *s = 0; if (redirige(n->redirs, &s)) statut = 1; restaure(s); }
        return;
    }
    struct fonction *f = cherche_fonction(av.v[0]);
    if (f || est_interne(av.v[0])) {
        struct sauve *s = 0;
        int reste = !strcmp(av.v[0], "exec") && av.n == 1;
        for (int i = 0; i < k; i++) affecte(n->mots.v[i], 0);
        if (redirige(n->redirs, reste ? 0 : &s)) statut = 1;
        else if (f) appelle(f, av.n, av.v);
        else statut = interne(av.n, av.v);
        restaure(s);
    } else if (dans_fils) {
        for (int i = 0; i < k; i++) affecte(n->mots.v[i], 1);
        if (redirige(n->redirs, 0)) _exit(1);
        lance_externe(av.v);
    }
}
