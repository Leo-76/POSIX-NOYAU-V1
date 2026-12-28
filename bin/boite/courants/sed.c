/* ---------- sed ---------- */
/* sed [-En] script | [-e script]... [-f fichier]... [fichier...] */
struct adresse { int genre; long n; regex_t r; };              /* 0 aucune, 1 ligne, 2 derniere, 3 motif */
struct ordre { struct adresse a, b; int nie, actif, commande, global, imprime, quel, saut; regex_t r; char *texte, *vers; FILE *sortie; };
struct sed_tampon { char *s; size_t n, cap; };
#define ORDRES 512
static struct ordre ordres[ORDRES];
static int n_ordres, sed_etendu, dernier_motif = -1;
static regex_t *motifs_sed[ORDRES];

static void met(struct sed_tampon *t, const char *s, size_t l)
{
    if (t->n + l + 1 > t->cap) { t->cap = (t->n + l) * 2 + 128; t->s = realloc(t->s, t->cap); if (!t->s) exit(2); }
    memcpy(t->s + t->n, s, l); t->n += l; t->s[t->n] = 0;
}
static void pose(struct sed_tampon *t, const char *s, size_t l) { t->n = 0; met(t, s, l); }

/* chaine extensible, partagee avec ed */
static void ajoute_c(char **d, size_t *n, size_t *cap, const char *s, size_t l)
{
    if (*n + l + 1 > *cap) { *cap = (*n + l) * 2 + 64; *d = realloc(*d, *cap); if (!*d) exit(2); }
    memcpy(*d + *n, s, l); *n += l; (*d)[*n] = 0;
}

/* jusqu'au delimiteur ; \delimiteur le rend litteral, \n devient une fin de ligne dans un motif */
static const char *lit_partie(const char *p, char sep, struct sed_tampon *d, int remplacement)
{
    pose(d, "", 0);
    while (*p && *p != sep && *p != '\n') {
        if (*p == '\\' && p[1]) {
            if (p[1] == sep) { met(d, &sep, 1); p += 2; continue; }
            if (p[1] == 'n' && !remplacement) { met(d, "\n", 1); p += 2; continue; }
            if (p[1] == '\n' && remplacement) { met(d, "\n", 1); p += 2; continue; }
            met(d, p++, 1);
        }
        met(d, p++, 1);
    }
    return *p == sep ? p + 1 : NULL;
}
static int compile_motif(regex_t *r, const char *m, int drapeaux, int no)
{
    if (!*m) { if (dernier_motif < 0) return -1; *r = *motifs_sed[dernier_motif]; return 0; }
    if (regcomp(r, m, drapeaux)) return -1;
    motifs_sed[no] = r; dernier_motif = no;
    return 0;
}
static const char *lit_adresse(const char *p, struct adresse *a, int no)
{
    if (isdigit(*p)) { char *f; a->genre = 1; a->n = strtol(p, &f, 10); return f; }
    if (*p == '$') { a->genre = 2; return p + 1; }
    if (*p == '/' || (*p == '\\' && p[1])) {
        if (*p == '\\') p++;
        static struct sed_tampon m;
        char sep = *p;
        if (!(p = lit_partie(p + 1, sep, &m, 0)) || compile_motif(&a->r, m.s, sed_etendu, no)) return NULL;
        a->genre = 3;
    }
    return p;
}
/* le texte de a, i et c : "a\" puis des lignes, ou sur la meme ligne */
static const char *lit_texte(const char *p, char **d)
{
    static struct sed_tampon t;
    pose(&t, "", 0);
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '\\' && p[1] == '\n') p += 2; else if (*p == '\\') p++;
    while (*p && *p != '\n') {
        if (*p == '\\' && p[1]) p++;
        met(&t, p++, 1);
    }
    *d = strdup(t.s);
    return p;
}
static int compile_sed(const char *p)
{
    int pile[32], niveau = 0;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == ';') p++;
        if (!*p) break;
        if (*p == '#') { while (*p && *p != '\n') p++; continue; }
        if (n_ordres == ORDRES) return -1;
        int no = n_ordres++;
        struct ordre *o = &ordres[no];
        if (!(p = lit_adresse(p, &o->a, no))) return -1;
        if (*p == ',') { if (!(p = lit_adresse(p + 1, &o->b, no))) return -1; }
        while (*p == ' ' || *p == '\t') p++;
        while (*p == '!') { o->nie = 1; p++; while (*p == ' ') p++; }
        o->commande = *p ? *p++ : 0; o->quel = 1;
        if (o->commande == '{') { if (niveau == 32) return -1; pile[niveau++] = no; continue; }
        if (o->commande == '}') { if (!niveau) return -1; ordres[pile[--niveau]].saut = no; }
        else if (o->commande == 's' || o->commande == 'y') {
            static struct sed_tampon m, r;
            char sep = *p++;
            if (!sep || sep == '\n' || !(p = lit_partie(p, sep, &m, o->commande == 'y')) || !(p = lit_partie(p, sep, &r, 1))) return -1;
            o->texte = strdup(r.s);
            if (o->commande == 'y') {
                static struct sed_tampon e;
                pose(&e, "", 0);
                for (const char *t = o->texte; *t; t++) { char c = *t; if (c == '\\' && t[1]) { c = *++t; if (c == 'n') c = '\n'; } met(&e, &c, 1); }
                free(o->texte); o->texte = strdup(e.s); o->vers = strdup(m.s);
                if (strlen(o->vers) != strlen(o->texte)) return -1;
            } else {
                int d = sed_etendu;
                while (*p && *p != ';' && *p != '\n' && *p != '}' && *p != ' ') {
                    if (*p == 'g') o->global = 1; else if (*p == 'p') o->imprime = 1; else if (*p == 'i') d |= REG_ICASE;
                    else if (isdigit(*p)) { char *f; o->quel = strtol(p, &f, 10); p = f; continue; }
                    else if (*p == 'w') {
                        p++; while (*p == ' ') p++;
                        const char *f = p; while (*p && *p != '\n') p++;
                        char *nom = strndup(f, p - f);
                        if (!(o->sortie = fopen(nom, "w"))) return -1;
                        break;
                    } else return -1;
                    p++;
                }
                if (compile_motif(&o->r, m.s, d, no)) return -1;
            }
        } else if (o->commande && strchr("aic", o->commande)) p = lit_texte(p, &o->texte);
        else if (o->commande && strchr("bt:rw", o->commande)) {
            while (*p == ' ' || *p == '\t') p++;
            const char *f = p;
            while (*p && *p != '\n' && !(*p == ';' && strchr("bt:", o->commande))) p++;
            o->texte = strndup(f, p - f);
            if (o->commande == 'w' && !(o->sortie = fopen(o->texte, "w"))) return -1;
        } else if (!o->commande || !strchr("dDgGhHlnNpPqx=", o->commande)) return -1;
        while (*p == ' ' || *p == '\t') p++;
        if (*p && *p != ';' && *p != '\n' && *p != '}' && *p != '#') return -1;
    }
    if (niveau) return -1;
    for (int k = 0; k < n_ordres; k++) if (ordres[k].commande == 'b' || ordres[k].commande == 't') {
        ordres[k].saut = n_ordres;
        if (*ordres[k].texte) {
            int j = 0;
            while (j < n_ordres && (ordres[j].commande != ':' || strcmp(ordres[j].texte, ordres[k].texte))) j++;
            if (j == n_ordres) return -1;
            ordres[k].saut = j;
        }
    }
    return 0;
}

static int substitue(struct ordre *o, struct sed_tampon *l)
{
    static struct sed_tampon d;
    regmatch_t m[10]; int vu = 0, fait = 0, eflags = 0;
    pose(&d, "", 0);
    char *p = l->s;
    while (!regexec(&o->r, p, 10, m, eflags)) {
        vu++;
        int remplace = o->global ? vu >= o->quel : vu == o->quel;
        met(&d, p, m[0].rm_so);
        if (remplace) {
            fait = 1;
            for (const char *t = o->texte; *t; t++) {
                int g = -1;
                if (*t == '&') g = 0;
                else if (*t == '\\' && t[1] >= '0' && t[1] <= '9') g = *++t - '0';
                else if (*t == '\\' && t[1]) { t++; char x = *t == 'n' ? '\n' : *t == 't' ? '\t' : *t; met(&d, &x, 1); continue; }
                if (g < 0) met(&d, t, 1); else if (m[g].rm_so >= 0) met(&d, p + m[g].rm_so, m[g].rm_eo - m[g].rm_so);
            }
        } else met(&d, p + m[0].rm_so, m[0].rm_eo - m[0].rm_so);
        if (m[0].rm_eo == m[0].rm_so) { if (!p[m[0].rm_eo]) { p += m[0].rm_eo; break; } met(&d, p + m[0].rm_eo, 1); p += m[0].rm_eo + 1; }
        else p += m[0].rm_eo;
        eflags = REG_NOTBOL;
        if ((remplace && !o->global) || !*p) break;
    }
    if (!fait) return 0;
    met(&d, p, strlen(p));
    pose(l, d.s, d.n);
    return 1;
}
/* la commande l : les caracteres non imprimables visibles, lignes repliees */
static void montre_l(const struct sed_tampon *t)
{
    int col = 0;
    for (size_t k = 0; k < t->n; k++) {
        unsigned char c = t->s[k];
        char v[8];
        const char *e = c == '\\' ? "\\\\" : c == '\a' ? "\\a" : c == '\b' ? "\\b" : c == '\f' ? "\\f" : c == '\r' ? "\\r" : c == '\t' ? "\\t" : c == '\v' ? "\\v" : c == '\n' ? "\\n" : NULL;
        if (!e) { if (c >= 32 && c < 127) v[0] = c, v[1] = 0; else snprintf(v, sizeof v, "\\%03o", c); e = v; }
        if (col + (int)strlen(e) > 69) { puts("\\"); col = 0; }
        fputs(e, stdout); col += strlen(e);
    }
    puts("$");
}

/* l'entree : tous les fichiers a la suite, avec une ligne d'avance pour reconnaitre la derniere */
static struct { char **av; int ac, i, sans_nom; FILE *f; char *l; size_t cap; int pleine; } entree_sed;
static void avance(void)
{
    entree_sed.pleine = 0;
    for (;;) {
        if (!entree_sed.f) {
            if (entree_sed.i < entree_sed.ac) entree_sed.f = ouvre(entree_sed.av[entree_sed.i++]);
            else if (entree_sed.sans_nom) entree_sed.f = stdin, entree_sed.sans_nom = 0;
            else return;
            if (!entree_sed.f) continue;
        }
        if (ligne_de(entree_sed.f, &entree_sed.l, &entree_sed.cap)) { entree_sed.pleine = 1; return; }
        ferme(entree_sed.f); entree_sed.f = NULL;
    }
}
static int correspond(struct adresse *a, const char *l, long n)
{
    regmatch_t m;
    return a->genre == 1 ? n == a->n : a->genre == 2 ? !entree_sed.pleine : a->genre == 3 ? !regexec(&a->r, l, 1, &m, 0) : 1;
}
static void vide_ajouts(struct ordre **q, int *nq)
{
    for (int k = 0; k < *nq; k++) {
        if (q[k]->commande == 'a') puts(q[k]->texte);
        else { FILE *f = fopen(q[k]->texte, "r"); int c; if (f) { while ((c = fgetc(f)) != EOF) putchar(c); fclose(f); } }
    }
    *nq = 0;
}
static int fait_sed(int ac, char **av)
{
    static struct sed_tampon script, l, garde, t;
    static struct ordre *ajouts[64];
    int muet = 0, i = 1, donne = 0, nq = 0;
    pose(&script, "", 0);
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'n') muet = 1;
            else if (*p == 'E' || *p == 'r') sed_etendu = REG_EXTENDED;
            else if (*p == 'e' || *p == 'f') {
                const char *v = p[1] ? p + 1 : ++i < ac ? av[i] : NULL;
                if (!v) goto usage_;
                donne = 1;
                if (*p == 'e') { met(&script, v, strlen(v)); met(&script, "\n", 1); }
                else {
                    FILE *f = fopen(v, "r");
                    if (!f) { echec(v); return 1; }
                    int c; while ((c = fgetc(f)) != EOF) { char x = c; met(&script, &x, 1); }
                    fclose(f); met(&script, "\n", 1);
                }
                break;
            } else goto usage_;
        }
    }
    if (!donne) { if (i >= ac) goto usage_; met(&script, av[i], strlen(av[i])); i++; }
    if (script.s[0] == '#' && script.s[1] == 'n' && (!script.s[2] || script.s[2] == '\n')) muet = 1;
    if (compile_sed(script.s)) { dprintf(2, "sed: script incorrect\n"); return 2; }
    entree_sed.av = av; entree_sed.ac = ac; entree_sed.i = i; entree_sed.sans_nom = i >= ac;
    avance();
    long n = 0;
    int substitution = 0, relance = 0;
    pose(&l, "", 0); pose(&garde, "", 0);
    while (relance || entree_sed.pleine) {
        if (!relance) { pose(&l, entree_sed.l, strlen(entree_sed.l)); avance(); n++; substitution = 0; }
        relance = 0;
        int efface = 0, fin = 0;
        for (int k = 0; k < n_ordres && !efface && !fin; k++) {
            struct ordre *o = &ordres[k];
            int ok = 1, ferme_intervalle = 0;
            if (o->a.genre) {
                if (!o->b.genre) ok = correspond(&o->a, l.s, n);
                else if (o->actif) { if (o->b.genre == 1 ? n >= o->b.n : correspond(&o->b, l.s, n)) o->actif = 0, ferme_intervalle = 1; }
                else { ok = correspond(&o->a, l.s, n); if (ok) { if (o->b.genre == 1 && o->b.n <= n) ferme_intervalle = 1; else o->actif = 1; } }
            }
            if (ok == o->nie) { if (o->commande == '{') k = o->saut; continue; }
            switch (o->commande) {
            case 's':
                if (substitue(o, &l)) { substitution = 1; if (o->imprime) puts(l.s); if (o->sortie) { fputs(l.s, o->sortie); fputc('\n', o->sortie); fflush(o->sortie); } }
                break;
            case 'y': for (char *p = l.s; *p; p++) { const char *q = strchr(o->vers, *p); if (q) *p = o->texte[q - o->vers]; } break;
            case 'd': efface = 1; break;
            case 'D': {
                char *f = strchr(l.s, '\n');
                efface = 1;
                if (f) { pose(&t, f + 1, strlen(f + 1)); pose(&l, t.s, t.n); relance = 1; }
                break;
            }
            case 'p': puts(l.s); break;
            case 'P': { char *f = strchr(l.s, '\n'); fwrite(l.s, 1, f ? (size_t)(f - l.s) : l.n, stdout); putchar('\n'); break; }
            case 'l': montre_l(&l); break;
            case '=': printf("%ld\n", n); break;
            case 'q': fin = 1; break;
            case 'a': case 'r': if (nq < 64) ajouts[nq++] = o; break;
            case 'i': puts(o->texte); break;
            case 'c': efface = 1; if (!o->b.genre || o->nie || ferme_intervalle) puts(o->texte); break;
            case 'g': pose(&l, garde.s, garde.n); break;
            case 'G': met(&l, "\n", 1); met(&l, garde.s, garde.n); break;
            case 'h': pose(&garde, l.s, l.n); break;
            case 'H': met(&garde, "\n", 1); met(&garde, l.s, l.n); break;
            case 'x': pose(&t, l.s, l.n); pose(&l, garde.s, garde.n); pose(&garde, t.s, t.n); break;
            case 'b': k = o->saut - 1; if (o->saut < n_ordres) k = o->saut; break;
            case 't': if (substitution) { substitution = 0; k = o->saut < n_ordres ? o->saut : n_ordres - 1; } break;
            case 'w': fputs(l.s, o->sortie); fputc('\n', o->sortie); fflush(o->sortie); break;
            case 'n':
                if (!entree_sed.pleine) { fin = 1; break; }
                if (!muet) puts(l.s);
                vide_ajouts(ajouts, &nq);
                pose(&l, entree_sed.l, strlen(entree_sed.l)); avance(); n++;
                break;
            case 'N':
                if (!entree_sed.pleine) { fin = 1; break; }
                vide_ajouts(ajouts, &nq);
                met(&l, "\n", 1); met(&l, entree_sed.l, strlen(entree_sed.l)); avance(); n++;
                break;
            }
        }
        if (!efface && !muet) puts(l.s);
        vide_ajouts(ajouts, &nq);
        if (fin) break;
    }
    return erreur;
usage_:
    dprintf(2, "usage: sed [-En] script | [-e script] [-f fichier] [fichier...]\n");
    return 2;
}
