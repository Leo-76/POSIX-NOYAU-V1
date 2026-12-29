static int saute(void) { return casse || continue_ || retour; }
/* gere break et continue a la fin d'un tour ; vrai s'il faut sortir de la boucle */
static int fin_de_tour(void)
{
    if (casse) { casse--; return 1; }
    if (continue_ && --continue_) return 1;
    return retour;
}
static int en_condition;
static void teste(struct noeud *n) { en_condition++; execute(n); en_condition--; }
static void sort_si_echec(void) { if (opt_e && statut && !en_condition && !saute()) quitte(statut); }

/* set -h : a la definition d'une fonction, retenir ou sont les commandes qu'elle appelle */
static void retient_corps(struct noeud *n)
{
    if (!n) return;
    if (n->type == N_CMD) {
        int k = 0;
        while (k < n->mots.n && affectation(n->mots.v[k])) k++;
        if (k < n->mots.n) {
            const char *m = n->mots.v[k];
            if (!strpbrk(m, "$`\"'\\/*?[") && !est_interne(m) && !cherche_fonction(m)) retient(m);
        }
        return;
    }
    retient_corps(n->a); retient_corps(n->b); retient_corps(n->c);
    for (struct cas *x = n->cas; x; x = x->suiv) retient_corps(x->corps);
}
static void execute(struct noeud *n)
{
    if (!n || saute() || (opt_n && !interactif)) return;
    if (opt_b && recu[SIGCHLD]) ramasse();
    verifie_pieges();
    if (n->redirs && n->type != N_CMD && n->type != N_SOUS) {
        struct sauve *s = 0; struct redir *r = n->redirs;
        if (redirige(r, &s)) statut = 1;
        else { n->redirs = 0; execute(n); n->redirs = r; }
        restaure(s);
        return;
    }
    switch (n->type) {
    case N_CMD:
        if (est_externe(n)) lance(n, 0); else commande_simple(n, 0);
        sort_si_echec();
        break;
    case N_TUBE: lance(n, 0); sort_si_echec(); break;
    case N_NON: teste(n->a); statut = !statut; break;
    case N_ET: teste(n->a); if (!statut) execute(n->b); break;
    case N_OU: teste(n->a); if (statut) execute(n->b); break;
    case N_SUITE: execute(n->a); execute(n->b); break;
    case N_FOND: lance(n->a, 1); break;
    case N_SOUS: lance(n, 0); sort_si_echec(); break;
    case N_GROUPE:
        execute(n->a); break;
    case N_SI:
        teste(n->a);
        if (saute()) break;
        if (!statut) execute(n->b); else if (n->c) execute(n->c); else statut = 0;
        break;
    case N_TANT: case N_JUSQUA: {
        int dernier = 0;
        dans_boucle++;
        for (;;) {
            teste(n->a);
            if (saute()) { if (fin_de_tour()) break; continue; }
            if ((n->type == N_TANT) != (statut == 0)) break;
            execute(n->b); dernier = statut;
            if (fin_de_tour()) break;
            if (recu[SIGINT] && interactif) break;
        }
        dans_boucle--; statut = dernier;
        break;
    }
    case N_POUR: {
        struct liste l = { 0 };
        if (n->sans_in) for (int i = 0; i < nparams; i++) pousse(&l, params[i]);
        else for (int i = 0; i < n->mots.n; i++) champs(n->mots.v[i], &l);
        if (!l.n) statut = 0;
        dans_boucle++;
        for (int i = 0; i < l.n; i++) {
            pose_var(n->nom, l.v[i], 0);
            execute(n->b);
            if (fin_de_tour()) break;
            if (recu[SIGINT] && interactif) break;
        }
        dans_boucle--;
        break;
    }
    case N_CAS: {
        char *m = simple(n->nom);
        int trouve = 0;
        for (struct cas *k = n->cas; k; k = k->suiv) {
            int ok = 0;
            for (int i = 0; i < k->motifs.n && !ok; i++) { char *p = motif(k->motifs.v[i]); ok = !fnmatch(p, m, 0); free(p); }
            if (ok) { trouve = 1; if (k->corps) execute(k->corps); else statut = 0; break; }
        }
        if (!trouve) statut = 0;
        free(m);
        break;
    }
    case N_FONCTION: {
        struct fonction *f = cherche_fonction(n->nom);
        if (!f) { f = alloue(sizeof *f); f->nom = copie(n->nom, strlen(n->nom)); f->suiv = fonctions; fonctions = f; }
        f->corps = n->a; statut = 0;
        if (opt_h) retient_corps(f->corps);
        break;
    }
    }
    verifie_pieges();
}
