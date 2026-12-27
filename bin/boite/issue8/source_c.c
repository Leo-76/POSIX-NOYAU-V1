/* ---------- xgettext : releve des messages d'un source C ---------- */
struct releve { char *ctx, *id, *idp, *ou; };
static struct { struct releve *v; int n, cap; } releves;
static struct { const char *nom; int id, idp; } cles[32] = {
    { "gettext", 1, 0 }, { "dgettext", 2, 0 }, { "dcgettext", 2, 0 }, { "ngettext", 1, 2 }, { "dngettext", 2, 3 }, { "dcngettext", 2, 3 } };
static int nb_cles = 6;
/* les chaines restent sous leur forme source : les echappements du C sont ceux des fichiers .po */
static void releve_note(const char *id, const char *idp, const char *fichier, int ligne)
{
    char ou[PATH_MAX + 16]; snprintf(ou, sizeof ou, "#: %s:%d\n", fichier, ligne);
    for (int i = 0; i < releves.n; i++)
        if (!strcmp(releves.v[i].id, id)) {
            struct tampon t = { 0 };
            ajoute(&t, releves.v[i].ou, strlen(releves.v[i].ou)); ajoute(&t, ou, strlen(ou));
            releves.v[i].ou = t.d;
            if (idp && !releves.v[i].idp) releves.v[i].idp = strdup(idp);
            return;
        }
    if (releves.n == releves.cap) { releves.cap = releves.cap * 2 + 64; releves.v = realloc(releves.v, releves.cap * sizeof *releves.v); if (!releves.v) exit(2); }
    releves.v[releves.n++] = (struct releve){ NULL, strdup(id), idp ? strdup(idp) : NULL, strdup(ou) };
}
static void source_c(const char *fichier, int tout)
{
    FILE *f = ouvre(fichier);
    if (!f) return;
    struct tampon s = { 0 }; int c;
    while ((c = getc(f)) != EOF) { char o = c; if (o) ajoute(&s, &o, 1); }
    ferme(f);
    if (!s.d) return;
    /* appel en cours d'analyse */
    int cle = -1, arg = 0, par = 0, ligne = 1, lcle = 0;
    struct tampon id = { 0 }, idp = { 0 };
    for (char *p = s.d; *p;) {
        if (*p == '\n') { ligne++; p++; }
        else if (isspace(*p)) p++;
        else if (p[0] == '/' && p[1] == '/') while (*p && *p != '\n') p++;
        else if (p[0] == '/' && p[1] == '*') {
            for (p += 2; *p && !(p[0] == '*' && p[1] == '/'); p++) ligne += *p == '\n';
            if (*p) p += 2;
        } else if (*p == '"' || *p == '\'') {
            char q = *p++, *debut = p;
            while (*p && *p != q && *p != '\n') p += *p == '\\' && p[1] ? 2 : 1;
            size_t n = p - debut;
            if (*p == q) p++;
            if (q != '"') continue;
            if (tout) { char *t = strndup(debut, n); if (*t) releve_note(t, NULL, fichier, ligne); free(t); }
            else if (cle >= 0 && par == 1) {
                if (arg == cles[cle].id) ajoute(&id, debut, n), lcle = ligne;
                else if (arg == cles[cle].idp) ajoute(&idp, debut, n);
            }
        } else if (isalpha(*p) || *p == '_') {
            char *debut = p;
            while (isalnum(*p) || *p == '_') p++;
            if (cle < 0 && !tout) {
                char *q = p; while (isspace(*q)) q++;
                if (*q != '(') continue;
                for (int k = 0; k < nb_cles; k++)
                    if (strlen(cles[k].nom) == (size_t)(p - debut) && !memcmp(cles[k].nom, debut, p - debut)) {
                        cle = k; arg = 1; par = 1; id.n = idp.n = 0; p = q + 1; break;
                    }
            }
        } else {
            if (cle >= 0) {
                if (*p == '(') par++;
                else if (*p == ',' && par == 1) arg++;
                else if (*p == ')' && !--par) {
                    if (id.n) releve_note(id.d, idp.n ? idp.d : NULL, fichier, lcle);
                    cle = -1;
                }
            }
            p++;
        }
    }
    free(s.d); free(id.d); free(idp.d);
}
