/* les fichiers "#pragma once" */
static const char *une_fois[256];
static int nune_fois;

static Mot *preprocesse(Mot *m)
{
    Mot tete = { 0 }, *f = &tete;
    int profondeur = 0, inclusions = 0;
    while (m->genre != T_FIN || m->s) {
        if (m->genre == T_FIN) { m = m->s; continue; }          /* fin d'un fichier inclus */
        if (!(m->debut && est(m, "#"))) {
            if (deploie(&m)) continue;
            f = f->s = clone(m); m = m->s;
            continue;
        }
        Mot *d = m->s;
        if (d->debut) { m = d; continue; }
        Mot *a = d->s, *suite = fin_de_ligne(a);
        if (est(d, "include")) {
            if (++inclusions > 2000) ERR_MOT(d, "inclusions sans fin");
            int ok;
            Mot *inc = ouvre_inclus(a, &ok);
            int deja = 0;
            for (int i = 0; i < nune_fois; i++) deja |= !strcmp(une_fois[i], inc->fichier);
            if (deja) { m = suite; continue; }
            Mot *q = inc;
            while (q->genre != T_FIN) q = q->s;
            q->s = suite; m = inc;
            continue;
        }
        if (est(d, "define")) definition(a);
        else if (est(d, "undef")) { if (a->genre == T_IDENT) retire_macro(a->t); }
        else if (est(d, "if") || est(d, "ifdef") || est(d, "ifndef")) {
            int vrai = est(d, "if") ? condition(a) : (cherche_macro(a->t) != NULL) == est(d, "ifdef");
            profondeur++;
            m = suite;
            while (!vrai) {                                     /* chercher une branche active */
                Mot *h = saute(m), *k = h->s, *b = k->s;
                m = fin_de_ligne(b);
                if (est(k, "endif")) { profondeur--; break; }
                if (est(k, "else")) break;
                vrai = est(k, "elif") ? condition(b) : (cherche_macro(b->t) != NULL) == est(k, "elifdef");
            }
            continue;
        } else if (est(d, "else") || est(d, "elif") || est(d, "elifdef") || est(d, "elifndef")) {
            if (!profondeur) ERR_MOT(d, "#%s sans #if", d->t);
            Mot *h = saute(suite);                              /* une branche a deja ete prise */
            while (!est(h->s, "endif")) h = saute(fin_de_ligne(h->s->s));
            profondeur--;
            m = fin_de_ligne(h->s->s);
            continue;
        } else if (est(d, "endif")) { if (!profondeur--) ERR_MOT(d, "#endif sans #if"); }
        else if (est(d, "error")) ERR_MOT(d, "#error %s", texte_de(ligne_de(a), NULL));
        else if (est(d, "warning")) fprintf(stderr, "%s:%d: attention: %s\n", d->fichier, d->ligne, texte_de(ligne_de(a), NULL));
        else if (est(d, "pragma")) { if (est(a, "once") && nune_fois < 256) une_fois[nune_fois++] = d->fichier; }
        else if (!est(d, "line") && d->genre != T_NOMBRE) ERR_MOT(d, "directive inconnue : #%s", d->t);
        m = suite;
    }
    f->s = clone(m);
    return tete.s;
}
