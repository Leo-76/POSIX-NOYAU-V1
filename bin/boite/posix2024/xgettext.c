/* la chaine decodee, pour comparer avec un fichier existant */
static int deja_present(const struct po *p, const char *brut)
{
    struct tampon q = { 0 }, t = { 0 };
    ajoute(&q, "\"", 1); ajoute(&q, brut, strlen(brut)); ajoute(&q, "\"", 1);
    int r = 0;
    if (!po_chaine(q.d, &t))
        for (int i = 0; i < p->n && !r; i++) r = !strcmp(p->m[i].cle, t.d ? t.d : "");
    free(q.d); free(t.d);
    return r;
}
static int fait_xgettext(int ac, char **av)
{
    static const char *u = "xgettext [-ajn] [-d domaine] [-K mot[:i[,j]]] [-p repertoire] [-x exclus] fichier.c...";
    int i = 1, tout = 0, joint_ = 0, numeros = 0; const char *dom = "messages", *dossier = NULL, *exclus_ = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'a') tout = 1; else if (*o == 'j') joint_ = 1; else if (*o == 'n') numeros = 1;
            else if (*o == 'd' || *o == 'p' || *o == 'K' || *o == 'k' || *o == 'x') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'd') dom = v; else if (l == 'p') dossier = v; else if (l == 'x') exclus_ = v;
                else if (!*v) nb_cles = 0;
                else if (nb_cles < 32) {
                    char *m = strdup(v), *x = strchr(m, ':');
                    int a = 1, b = 0;
                    if (x) { *x++ = 0; a = atoi(x); char *y = strchr(x, ','); if (y) b = atoi(y + 1); }
                    cles[nb_cles].nom = m; cles[nb_cles].id = a; cles[nb_cles].idp = b; nb_cles++;
                }
                break;
            } else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    for (; i < ac; i++) source_c(av[i], tout);
    if (erreur) return 1;
    char chemin[PATH_MAX];
    snprintf(chemin, sizeof chemin, "%s%s%s.po", dossier ? dossier : "", dossier ? "/" : "", dom);
    static struct po avant; struct stat st;
    int complete = joint_ && !stat(chemin, &st);
    if (complete) { po_lit(&avant, chemin); if (avant.fautes) return 1; }
    static struct po exclus;
    if (exclus_) { po_lit(&exclus, exclus_); if (exclus.fautes) return 1; }
    FILE *f = fopen(chemin, complete ? "a" : "w");
    if (!f) { echec(chemin); return 1; }
    for (int k = 0, premier = !complete; k < releves.n; k++) {
        struct releve *r = &releves.v[k];
        if (!*r->id || (complete && deja_present(&avant, r->id)) || (exclus_ && deja_present(&exclus, r->id))) continue;
        if (!premier) fputc('\n', f);
        premier = 0;
        if (numeros) fputs(r->ou, f);
        fprintf(f, "msgid \"%s\"\n", r->id);
        if (r->idp) fprintf(f, "msgid_plural \"%s\"\nmsgstr[0] \"\"\nmsgstr[1] \"\"\n", r->idp);
        else fputs("msgstr \"\"\n", f);
    }
    if (ferror(f) | fclose(f)) { echec(chemin); return 1; }
    return 0;
}
