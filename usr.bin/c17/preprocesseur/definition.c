static Mot *expanse_liste(Mot *m)          /* une copie de la liste, entierement expansee */
{
    Mot tete = { 0 }, *f = &tete;
    while (m->genre != T_FIN) {
        if (deploie(&m)) continue;
        f = f->s = clone(m); m = m->s;
    }
    f->s = clone(m);
    return tete.s;
}

/* ---------- directives ---------- */
static const char *chemins[16];
static int nchemins;
static int evalue_si(Mot *m);              /* dans c17_cc.h */

static char *lit_fichier(const char *chemin)
{
    FILE *f = strcmp(chemin, "-") ? fopen(chemin, "r") : stdin;
    if (!f) return NULL;
    size_t cap = 4096, n = 0, k;
    char *b = malloc(cap);
    while (b && (k = fread(b + n, 1, cap - n - 1, f)) > 0) {
        n += k;
        if (n + 1 >= cap) b = realloc(b, cap *= 2);
    }
    if (f != stdin) fclose(f);
    if (!b) return NULL;
    b[n] = 0;
    return b;
}
static Mot *fin_de_ligne(Mot *m) { while (!m->debut) m = m->s; return m; }
/* les mots de la ligne, termines par T_FIN */
static Mot *ligne_de(Mot *m)
{
    Mot tete = { 0 }, *f = &tete;
    for (; !m->debut; m = m->s) f = f->s = clone(m);
    Mot *z = clone(m); z->genre = T_FIN; z->t = ""; f->s = z;
    return tete.s;
}
static int condition(Mot *m)
{
    /* "defined" d'abord, puis les macros, puis les noms restants valent 0 */
    Mot *l = ligne_de(m), tete = { 0 }, *f = &tete;
    for (; l->genre != T_FIN; l = l->s) {
        if (est(l, "defined")) {
            Mot *x = l->s;
            int par = est(x, "(");
            if (par) x = x->s;
            if (x->genre != T_IDENT) ERR_MOT(l, "nom attendu apres defined");
            f = f->s = nouveau_mot(T_NOMBRE, cherche_macro(x->t) ? "1" : "0", 1, l);
            l = par ? x->s : x;
            continue;
        }
        f = f->s = clone(l);
    }
    f->s = clone(l);
    Mot *e = expanse_liste(tete.s);
    for (Mot *p = e; p->genre != T_FIN; p = p->s) if (p->genre == T_IDENT) { p->genre = T_NOMBRE; p->t = "0"; }
    return evalue_si(e);
}
/* saute un groupe inactif ; rend le "#" du #else, #elif ou #endif qui le clot */
static Mot *saute(Mot *m)
{
    int prof = 0;
    for (; m->genre != T_FIN; m = m->s) {
        if (!(m->debut && est(m, "#")) || m->s->debut) continue;
        const char *d = m->s->t;
        if (!strcmp(d, "if") || !strcmp(d, "ifdef") || !strcmp(d, "ifndef")) prof++;
        else if (!strcmp(d, "endif")) { if (!prof) return m; prof--; }
        else if (!prof && (!strcmp(d, "else") || !strcmp(d, "elif") || !strcmp(d, "elifdef") || !strcmp(d, "elifndef"))) return m;
    }
    ERR_MOT(m, "#if sans #endif");
    return m;
}
static void definition(Mot *m)
{
    if (m->debut || m->genre != T_IDENT) ERR_MOT(m, "nom de macro attendu");
    Macro *mc = pose_macro(m->t);
    Mot *p = m->s;
    if (!p->debut && est(p, "(") && !p->blanc) {
        mc->fonction = 1;
        mc->param = zalloc(128 * sizeof *mc->param);
        p = p->s;
        while (!est(p, ")")) {
            if (p->debut || mc->nparam >= 127) ERR_MOT(m, "liste de parametres incorrecte");
            if (est(p, "...")) { mc->variadique = 1; mc->param[mc->nparam++] = "__VA_ARGS__"; p = p->s; }
            else {
                if (p->genre != T_IDENT) ERR_MOT(p, "parametre attendu");
                mc->param[mc->nparam++] = p->t; p = p->s;
                if (est(p, "...")) { mc->variadique = 1; p = p->s; }
                else if (est(p, ",")) p = p->s;
            }
        }
        p = p->s;
    }
    Mot tete = { 0 }, *f = &tete;
    for (; !p->debut; p = p->s) f = f->s = clone(p);
    mc->corps = tete.s;
}
