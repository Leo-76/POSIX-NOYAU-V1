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
static Membre *membre_nomme(Type *t, const char *n) { for (Membre *m = t->membres; m; m = m->s) if (m->nom && !strcmp(m->nom, n)) return m; return NULL; }
/* rend le nombre d'elements d'un tableau */
static long init_liste(Type *t, long decal, Liste *l, int accolades)
{
    long i = 0, max = 0;
    Membre *m = t->k == K_STRUCT ? t->membres : NULL;
    for (;;) {
        if (accolades && !attente && accepte("}")) break;
        Type *et; long d;
        if (accolades && !attente && (est(mot, "[") || est(mot, "."))) {
            if (accepte("[")) {
                if (t->k != K_TABLEAU) ERR_MOT(mot, "indice hors d'un tableau");
                i = constante_entiere(); exige("]");
                if (i < 0 || (t->n >= 0 && i >= t->n)) ERR_MOT(mot, "indice hors du tableau");
            } else {
                avance();
                if (t->k != K_STRUCT || !(m = membre_nomme(t, mot->t))) ERR_MOT(mot, "membre inconnu : %s", mot->t);
                avance();
            }
            if (!est(mot, "[") && !est(mot, ".")) exige("=");
        }
        if (t->k == K_TABLEAU) { if (t->n >= 0 && i >= t->n) ERR_MOT(mot, "trop d'elements"); et = t->base; d = decal + i * et->taille; }
        else { if (!m) ERR_MOT(mot, "trop d'elements"); et = m->type; d = decal + m->offset; }
        if (accolades && (est(mot, "[") || est(mot, "."))) init_liste(et, d, l, 0);          /* designations enchainees */
        else lit_init(et, d, l);
        if (t->k == K_TABLEAU) { if (++i > max) max = i; }
        else m = t->est_union ? NULL : m->s;
        if (accolades) { if (!accepte(",")) { exige("}"); break; } continue; }
        if (t->k == K_TABLEAU ? t->n >= 0 && i >= t->n : !m) break;
        if (!est(mot, ",") || est(mot->s, "}") || est(mot->s, "[") || est(mot->s, ".")) break;
        avance();
    }
    return max;
}
