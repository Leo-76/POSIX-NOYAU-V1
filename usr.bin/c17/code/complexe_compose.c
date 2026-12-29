/* a op= b : l'adresse de a n'est calculee qu'une fois, gardee dans une variable cachee */
static Noeud *compose_complexe(int g, Noeud *a, Noeud *b, Mot *m)
{
    if (!*nom_fonction) ERR_MOT(m, "affectation hors d'une fonction");
    cadre += 8;
    Var *v = zalloc(sizeof *v);
    v->nom = ""; v->type = pointeur(a->type); v->local = 1; v->offset = -cadre; v->sym = -1;
    Noeud *p = noeud(N_VAR); p->var = v; p->type = v->type;
    Noeud *adr = noeud(N_ADRESSE); adr->g = a; adr->type = v->type;
    Noeud *pose = binaire(N_AFFECTE, p, adr, v->type);
    Noeud *p1 = noeud(N_VAR); p1->var = v; p1->type = v->type;
    Noeud *p2 = noeud(N_VAR); p2->var = v; p2->type = v->type;
    Noeud *lu = valeur(dereference(p1, m));
    Noeud *calcul = lu->type->complexe || b->type->complexe ? operation_complexe(g, lu, b, m) : arithmetique(g, lu, b, m);
    Noeud *ecrit = affecte(dereference(p2, m), calcul, m);
    Noeud *n = binaire(N_VIRGULE, pose, ecrit, ecrit->type);
    n->mot = m;
    return n;
}
/* valeur d'une constante complexe : les appels que c17 a lui-meme produits */
static long double evalue_reel(Noeud *n);
static void evalue_complexe(Noeud *n, long double *re, long double *im)
{
    Noeud *f = n->genre == N_APPEL && n->g->genre == N_ADRESSE && n->g->g->genre == N_VAR ? n->g->g : NULL;
    if (!f || strncmp(f->var->nom, "__c17_", 6)) ERR_MOT(n->mot, "expression non constante");
    const char *nom = f->var->nom + 6;
    Noeud *a = n->args;
    if (strstr(nom, "op")) {
        long double c, d;
        evalue_complexe(a, re, im); evalue_complexe(a->suite, &c, &d);
        long double x = *re, y = *im, q;
        switch (evalue(a->suite->suite, NULL)) {
        case 0: *re = x + c; *im = y + d; break;
        case 1: *re = x - c; *im = y - d; break;
        case 2: *re = x * c - y * d; *im = x * d + y * c; break;
        case 3: q = c * c + d * d; *re = (x * c + y * d) / q; *im = (y * c - x * d) / q; break;
        default: *re = -x; *im = -y;
        }
    } else if (strstr(nom, "_de_")) evalue_complexe(a, re, im);
    else if (!strstr(nom, "eg")) { *re = evalue_reel(a); *im = evalue_reel(a->suite); }
    else ERR_MOT(n->mot, "expression non constante");
    int taille = n->type->complexe->taille;
    if (taille == 4) { *re = (float)*re; *im = (float)*im; }
    else if (taille == 8) { *re = (double)*re; *im = (double)*im; }
}
