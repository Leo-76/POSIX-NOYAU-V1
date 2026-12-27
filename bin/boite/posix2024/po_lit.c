/* ---------- lecture d'un fichier .po, commune a msgfmt et xgettext -j ---------- */
struct tampon { char *d; size_t n, cap; };
static void ajoute(struct tampon *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap) { t->cap = (t->n + n + 1) * 2 + 32; t->d = realloc(t->d, t->cap); if (!t->d) exit(2); }
    memcpy(t->d + t->n, s, n); t->n += n; t->d[t->n] = 0;
}
/* cle : contexte \004 msgid [\0 msgid_plural] ; texte : formes separees par des zeros */
struct message { char *cle, *texte; size_t lc, lt; int flou, formes, format_c; char dom[64]; int ligne; };
struct po { struct message *m; int n, cap; const char *fichier; int ligne, fautes; };
static void po_faute(struct po *p, int ligne, const char *quoi) { dprintf(2, "%s:%d: %s\n", p->fichier, ligne, quoi); p->fautes++; erreur = 1; }
/* chaine entre guillemets, ajoutee a t */
static int po_chaine(const char *s, struct tampon *t)
{
    while (isspace(*s)) s++;
    if (*s++ != '"') return -1;
    for (; *s && *s != '"'; s++) {
        char c = *s;
        if (c == '\\') {
            const char *k;
            c = *++s;
            if (!c) return -1;
            if ((k = strchr("abfnrtv", c))) c = "\a\b\f\n\r\t\v"[k - "abfnrtv"];
            else if (c >= '0' && c <= '7') { int v = 0; for (int n = 0; n < 3 && *s >= '0' && *s <= '7'; n++) v = v * 8 + *s++ - '0'; c = v; s--; }
            else if (c == 'x' && isxdigit(s[1])) { int v = 0; while (isxdigit(s[1])) { int x = *++s; v = v * 16 + (isdigit(x) ? x - '0' : (x | 32) - 'a' + 10); } c = v; }
        }
        ajoute(t, &c, 1);
    }
    if (*s++ != '"') return -1;
    while (isspace(*s)) s++;
    return *s ? -1 : 0;
}
struct entree_po { struct tampon ctx, id, idp, str; int a_ctx, a_id, a_idp, a_str, flou, c, ligne; char *courant; };
static void po_range(struct po *p, struct entree_po *e, const char *dom)
{
    if (!e->a_id && !e->a_str) { e->flou = e->c = 0; return; }
    if (!e->a_id || !e->a_str) po_faute(p, e->ligne, "entree incomplete");
    else {
        struct tampon cle = { 0 };
        if (e->a_ctx) { ajoute(&cle, e->ctx.d ? e->ctx.d : "", e->ctx.n); ajoute(&cle, "\004", 1); }
        ajoute(&cle, e->id.d ? e->id.d : "", e->id.n);
        if (e->a_idp) { ajoute(&cle, "", 1); ajoute(&cle, e->idp.d ? e->idp.d : "", e->idp.n); }
        if (!cle.d) ajoute(&cle, "", 0);
        if (!e->str.d) ajoute(&e->str, "", 0);
        if (p->n == p->cap) { p->cap = p->cap * 2 + 64; p->m = realloc(p->m, p->cap * sizeof *p->m); if (!p->m) exit(2); }
        struct message *m = &p->m[p->n];
        *m = (struct message){ .cle = cle.d, .texte = e->str.d, .lc = cle.n, .lt = e->str.n, .flou = e->flou, .formes = e->a_str, .format_c = e->c, .ligne = e->ligne };
        snprintf(m->dom, sizeof m->dom, "%s", dom);
        for (int i = 0; i < p->n; i++)
            if (!strcmp(p->m[i].cle, m->cle) && !strcmp(p->m[i].dom, m->dom)) { po_faute(p, e->ligne, "msgid defini deux fois"); break; }
        p->n++;
        e->str = (struct tampon){ 0 };
    }
    e->ctx.n = e->id.n = e->idp.n = e->str.n = 0;
    e->a_ctx = e->a_id = e->a_idp = e->a_str = e->flou = e->c = 0;
}
static int po_mot(const char **s, const char *m)
{
    size_t n = strlen(m);
    if (strncmp(*s, m, n) || !(isspace((*s)[n]) || (*s)[n] == '"')) return 0;
    *s += n;
    return 1;
}
static void po_lit(struct po *p, const char *fichier)
{
    FILE *f = ouvre(fichier);
    if (!f) { p->fautes++; return; }
    p->fichier = fichier; p->ligne = 0;
    struct entree_po e = { 0 }; struct tampon *ou = NULL; char dom[64] = "", *l = NULL; size_t cap = 0;
    while (ligne_de(f, &l, &cap)) {
        const char *s = l;
        p->ligne++;
        while (isspace(*s)) s++;
        if (!*s) continue;
        if (*s == '#') {
            if (e.a_str) po_range(p, &e, dom), ou = NULL;
            if (s[1] == ',') { if (strstr(s, "fuzzy")) e.flou = 1; if (strstr(s, "c-format") && !strstr(s, "no-c-format")) e.c = 1; }
            continue;
        }
        if (e.a_str && (!strncmp(s, "msgctxt", 7) || !strncmp(s, "domain", 6) || (po_mot(&(const char *){ s }, "msgid")))) po_range(p, &e, dom), ou = NULL;
        if (po_mot(&s, "domain")) {
            struct tampon t = { 0 };
            if (po_chaine(s, &t)) po_faute(p, p->ligne, "domaine incorrect");
            else snprintf(dom, sizeof dom, "%s", t.d ? t.d : "");
            free(t.d); ou = NULL; continue;
        }
        if (po_mot(&s, "msgctxt")) ou = &e.ctx, e.a_ctx = 1, e.ligne = p->ligne;
        else if (po_mot(&s, "msgid_plural")) ou = &e.idp, e.a_idp = 1;
        else if (po_mot(&s, "msgid")) { ou = &e.id; e.a_id = 1; e.ligne = p->ligne; }
        else if (!strncmp(s, "msgstr[", 7)) {
            char *fin; long k = strtol(s + 7, &fin, 10);
            if (*fin != ']' || k != e.a_str || !e.a_idp) po_faute(p, p->ligne, "msgstr[n] inattendu");
            if (e.a_str) ajoute(&e.str, "", 1);
            s = *fin == ']' ? fin + 1 : fin; ou = &e.str; e.a_str++;
        } else if (po_mot(&s, "msgstr")) {
            if (e.a_idp) po_faute(p, p->ligne, "msgstr[0] attendu");
            ou = &e.str; e.a_str = 1;
        } else if (*s != '"' || !ou) { po_faute(p, p->ligne, "ligne incomprise"); continue; }
        if (po_chaine(s, ou)) po_faute(p, p->ligne, "chaine incorrecte");
    }
    po_range(p, &e, dom);
    free(l); ferme(f);
}
