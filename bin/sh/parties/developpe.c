static void developpe(const char *s, struct champ *c, int guill, int doc)
{
    if (!guill && !doc && *s == '~' && (!s[1] || s[1] == '/' || (tilde_affectation && s[1] == ':'))) { const char *h = lit_var("HOME"); if (h) { met_s(c, h, CITE); s++; } }
    while (*s) {
        if (*s == '$' && s[1]) { s = dollar(s + 1, c, guill || doc); continue; }
        if (*s == '`') {
            struct tampon t = { 0 }; ajoute_s(&t, ""); s++;
            while (*s && *s != '`') { if (*s == '\\' && s[1] && strchr("`\\$", s[1])) s++; ajoute(&t, *s++); }
            if (*s) s++;
            substitue_commande(t.s, c, guill || doc); free(t.s);
            continue;
        }
        if (*s == '\\') {
            if (s[1] == '\n') { s += 2; continue; }
            if (s[1] && ((!guill && !doc) || strchr(doc ? "$`\\" : "$`\"\\", s[1]))) { met(c, s[1], CITE); s += 2; continue; }
            met(c, *s++, CITE);
            continue;
        }
        if (!doc && *s == '"') {
            const char *f = ++s; struct tampon t = { 0 }; ajoute_s(&t, "");
            /* repere le guillemet fermant sans s'arreter dans $( ) ou ${ } */
            f = fin_guillemets(f);
            for (const char *p = s; p < f; p++) ajoute(&t, *p);
            if (c->vide_cite >= 0) c->vide_cite = 1;
            developpe(t.s, c, 1, 0);
            free(t.s);
            s = *f ? f + 1 : f;
            continue;
        }
        if (!guill && !doc && *s == '\'') {
            s++;
            if (c->vide_cite >= 0) c->vide_cite = 1;
            while (*s && *s != '\'') met(c, *s++, CITE);
            if (*s) s++;
            continue;
        }
        if (tilde_affectation && !guill && !doc && *s == ':' && s[1] == '~' && (!s[2] || s[2] == '/' || s[2] == ':') && lit_var("HOME")) {
            met(c, ':', 0);
            met_s(c, lit_var("HOME"), CITE);
            s += 2;
            continue;
        }
        met(c, *s++, guill || doc ? CITE : mot_parametre ? DECOUPE : 0);
    }
}
