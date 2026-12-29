/* lit l'initialiseur de v ; complete la taille d'un tableau */
static Noeud *initialiseur(Var *v)
{
    Liste l = { { 0 }, NULL };
    l.fin = &l.tete;
    if (v->type->k == K_TABLEAU && v->type->n < 0) {
        long n = lit_init(v->type, 0, &l);
        v->type = tableau(v->type->base, n);
    } else lit_init(v->type, 0, &l);
    return l.tete.suite;
}
/* un objet a duree de vie statique */
static int en_statique;
static void emet_objet(Var *v, const char *nom, int global, int initialise)
{
    en_statique++;
    Noeud *elements = initialise ? initialiseur(v) : NULL;
    en_statique--;
    Type *t = v->type;
    if ((t->k == K_TABLEAU && t->n < 0) || (t->k == K_STRUCT && !t->complet)) {
        if (t->k != K_TABLEAU) ERR_MOT(mot, "%s : type incomplet", nom);
        v->type = t = tableau(t->base, 1);
    }
    int a = t->align < 1 ? 1 : t->align;
    if (v->sym < 0) v->sym = symbole(nom, SEC_AUCUNE, 0, 0, global);
    Symbole *s = &syms[v->sym];
    s->global = global; s->taille = t->taille;
    int don = v->tls ? SEC_TDATA : SEC_DON;
    if (!elements) {
        long *zone = v->tls ? &taille_tbss : &taille_bss;
        *zone = (*zone + a - 1) / a * a;
        s->sec = v->tls ? SEC_TBSS : SEC_BSS; s->valeur = *zone; *zone += t->taille ? t->taille : 1;
        return;
    }
    aligne(&sec[don], a < 8 ? 8 : a);
    long base = sec[don].n;
    octets(&sec[don], NULL, t->taille);
    s->sec = don; s->valeur = base;
    for (Noeud *i = elements; i; i = i->suite) {
        if (nu(i->type)->complexe) {
            long double v[2];
            evalue_complexe(i->g, &v[0], &v[1]);
            Type *r = nu(i->type)->complexe;
            for (int k = 0; k < 2; k++) {
                unsigned char *o = sec[don].p + base + i->val + k * r->taille;
                if (r->taille == 4) { float f = v[k]; memcpy(o, &f, 4); }
                else if (r->taille == 8) { double d = v[k]; memcpy(o, &d, 8); }
                else memcpy(o, &v[k], 10);
            }
            continue;
        }
        if (i->type->k == K_STRUCT) ERR_MOT(i->mot, "expression non constante");
        if (etendu(i->type)) {          /* 10 octets utiles sur 16 */
            long double v = evalue_reel(i->g);
            memcpy(sec[don].p + base + i->val, &v, 10);
            continue;
        }
        Var *cible = NULL;
        long x = evalue(i->g, &cible);
        if (cible) {
            if (i->type->taille != 8) ERR_MOT(i->mot, "adresse dans un objet trop petit");
            relocation(don, base + i->val, R_64, symbole_de(cible), x);
            x = 0;
        }
        unsigned char *ou = sec[don].p + base + i->val;
        if (i->membre) {          /* champ de bits : n'ecrire que les siens */
            unsigned long v = 0, masque = i->membre->largeur == 64 ? ~0UL : (1UL << i->membre->largeur) - 1;
            memcpy(&v, ou, i->type->taille);
            v = (v & ~(masque << i->membre->bit)) | ((x & masque) << i->membre->bit);
            memcpy(ou, &v, i->type->taille);
        } else memcpy(ou, &x, i->type->taille);
    }
}
