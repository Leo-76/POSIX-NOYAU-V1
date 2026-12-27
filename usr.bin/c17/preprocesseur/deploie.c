/* si *pm commence un appel de macro, le remplace par son expansion */
static int deploie(Mot **pm)
{
    Mot *m = *pm;
    if (m->genre != T_IDENT || dans_cache(m->cache, m->t)) return 0;
    Macro *mc = cherche_macro(m->t);
    if (!mc) return 0;
    Mot *apres = m->s, *corps;
    if (mc->special) {
        char b[32];
        if (mc->special == 1) snprintf(b, sizeof b, "%d", m->ligne), corps = nouveau_mot(T_NOMBRE, b, strlen(b), m);
        else { char *s = zalloc(strlen(m->fichier) + 3); sprintf(s, "\"%s\"", m->fichier); corps = nouveau_mot(T_CHAINE, s, strlen(s), m); }
        corps->s = apres; *pm = corps;
        return 1;
    }
    if (!mc->fonction) corps = substitue(mc, NULL, m);
    else {
        if (!est(apres, "(")) return 0;
        Mot **args = zalloc((mc->nparam + 1) * sizeof *args), *p = apres->s;
        int n = 0;
        for (;;) {
            Mot tete = { 0 }, *f = &tete;
            int prof = 0;
            while (p->genre != T_FIN && (prof || (!est(p, ")") && (!est(p, ",") || (mc->variadique && n >= mc->nparam - 1))))) {
                if (est(p, "(")) prof++;
                if (est(p, ")")) prof--;
                f = f->s = clone(p); p = p->s;
            }
            if (p->genre == T_FIN) ERR_MOT(m, "appel de la macro %s non ferme", m->t);
            Mot *z = clone(p); z->genre = T_FIN; z->t = ""; f->s = z;
            if (n < mc->nparam) args[n] = tete.s;
            n++;
            if (est(p, ")")) break;
            p = p->s;
        }
        if (mc->nparam == 0 && n == 1 && args[0] == NULL) n = 0;
        if (mc->variadique && n == mc->nparam - 1) { Mot *z = clone(p); z->genre = T_FIN; z->t = ""; args[n++] = z; }
        if (n != mc->nparam && !(mc->nparam == 0 && n == 1)) ERR_MOT(m, "nombre d'arguments incorrect pour %s", m->t);
        apres = p->s;
        corps = substitue(mc, args, m);
    }
    if (!corps) { *pm = apres; apres->debut |= m->debut; return 1; }
    for (Mot *c = corps; ; c = c->s) {
        c->cache = ajoute_cache(c->cache ? c->cache : m->cache, mc->nom);
        if (!c->s) { c->s = apres; break; }
    }
    corps->debut = m->debut; corps->blanc = m->blanc;
    *pm = corps;
    return 1;
}
