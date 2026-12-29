/* ---------- initialiseurs ---------- */
typedef struct { Noeud tete, *fin; } Liste;
static Noeud *attente;          /* expression deja lue, a placer */
static void element(Liste *l, long decal, Type *t, Noeud *e)
{
    Noeud *i = noeud(N_INIT);
    i->val = decal; i->type = t; i->g = e; i->mot = e->mot;
    l->fin = l->fin->suite = i;
}
static long lit_init(Type *t, long decal, Liste *l);
/* le membre designe, au besoin dans un membre sans nom ; "haut" recoit le membre de t qui le porte */
static Membre *membre_nomme(Type *t, const char *n, long *decal, Membre **haut)
{
    for (Membre *m = t->membres; m; m = m->s) {
        if (m->nom) { if (!strcmp(m->nom, n)) { *decal += m->offset; *haut = m; return m; } continue; }
        if (m->type->k != K_STRUCT) continue;
        long d = *decal + m->offset;
        Membre *dedans, *x = membre_nomme(m->type, n, &d, &dedans);
        if (x) { *decal = d; *haut = m; return x; }
    }
    return NULL;
}
/* rend le nombre d'elements d'un tableau ; accolades : 1 liste entre accolades, 0 sans,
   2 sans accolades mais le premier element est designe (.a.b, ou membre d'un membre sans nom) */
static long init_liste(Type *t, long decal, Liste *l, int accolades)
{
    long i = 0, max = 0;
    Membre *m = t->k == K_STRUCT ? t->membres : NULL;
    for (;;) {
        if (accolades == 1 && !attente && accepte("}")) break;
        Type *et; long d;
        Membre *vise = NULL;                       /* membre designe par son nom */
        long place = 0;
        int designe = !attente && (accolades == 1 || accolades == 2) && (est(mot, "[") || est(mot, "."));
        if (accolades == 2) accolades = 0;                  /* la suite vient dans l'ordre */
        if (designe) {
            if (accepte("[")) {
                if (t->k != K_TABLEAU) ERR_MOT(mot, "indice hors d'un tableau");
                i = constante_entiere(); exige("]");
                if (i < 0 || (t->n >= 0 && i >= t->n)) ERR_MOT(mot, "indice hors du tableau");
            } else {
                Mot *point = mot;
                avance();
                place = decal;
                if (t->k != K_STRUCT || !(vise = membre_nomme(t, mot->t, &place, &m))) ERR_MOT(mot, "membre inconnu : %s", mot->t);
                if (vise != m) {                    /* dans un membre sans nom : on y entre */
                    mot = point;
                    init_liste(m->type, decal + m->offset, l, 2);
                    vise = NULL;
                    goto suivant;
                }
                avance();
            }
            if (!est(mot, "[") && !est(mot, ".")) exige("=");
        }
        if (t->k == K_TABLEAU) { if (t->n >= 0 && i >= t->n) ERR_MOT(mot, "trop d'elements"); et = t->base; d = decal + i * et->taille; }
        else { if (!m) ERR_MOT(mot, "trop d'elements"); if (!vise) { vise = m; place = decal + m->offset; } et = vise->type; d = place; }
        Noeud *avant = l->fin;
        if (designe && (est(mot, "[") || est(mot, "."))) init_liste(et, d, l, 2);          /* designations enchainees */
        else lit_init(et, d, l);
        if (t->k == K_STRUCT && vise->largeur) for (Noeud *x = avant->suite; x; x = x->suite) x->membre = vise;
    suivant:
        if (t->k == K_TABLEAU) { if (++i > max) max = i; }
        else m = t->est_union ? NULL : m->s;
        if (accolades) { if (!accepte(",")) { exige("}"); break; } continue; }
        if (t->k == K_TABLEAU ? t->n >= 0 && i >= t->n : !m) break;
        if (!est(mot, ",") || est(mot->s, "}") || est(mot->s, "[") || est(mot->s, ".")) break;
        avance();
    }
    return max;
}
