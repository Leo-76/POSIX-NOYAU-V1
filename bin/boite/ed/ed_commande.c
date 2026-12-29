/* execute une commande ; rend 1 pour quitter, -1 en cas d'erreur */
static int ed_commande(struct ed *e, const char *p)
{
    long a = e->cur, b = e->cur, x; int nb = 0, r;
    while (*p == ' ') p++;
    if (*p == ',' || *p == '%') a = 1, b = e->n, nb = 2, p++;
    else if (*p == ';') a = e->cur, b = e->n, nb = 2, p++;
    else if ((r = ed_adresse(e, &p, &x))) { if (r < 0) return -1; a = b = x; nb = 1; }
    while (*p == ',' || *p == ';') {
        if (*p++ == ';') e->cur = b;
        if ((r = ed_adresse(e, &p, &x)) < 0) return -1;
        a = nb ? b : 1; b = r ? x : nb ? b : e->n; nb = 2;
    }
    while (*p == ' ') p++;
    char c = *p ? *p++ : 0;
    if (a > b) return ed_echec(e, "intervalle inverse");

    if (c == 'g' || c == 'v' || c == 'G' || c == 'V') {
        int demande = c == 'G' || c == 'V';
        if (e->global) return ed_echec(e, "g imbrique");
        if (!nb) a = 1, b = e->n;
        char sep = *p, m[256];
        if (!sep || sep == ' ') return ed_echec(e, "delimiteur manquant");
        p = ed_partie(p + 1, sep, m, sizeof m);
        regex_t re; regmatch_t rm;
        if (ed_compile(e, m, &re)) return -1;
        /* les lignes choisies sont reperees par leur adresse memoire, qui survit aux deplacements */
        long k = 0; char **choisies = malloc((e->n + 1) * sizeof *choisies);
        for (long i = a; i >= 1 && i <= b; i++) if (!regexec(&re, e->l[i], 1, &rm, 0) == (c == 'g' || c == 'G')) choisies[k++] = e->l[i];
        regfree(&re);
        /* la liste de commandes continue tant qu'une ligne finit par "\" */
        char *liste = NULL, *lu = NULL, *dernier = NULL; size_t ln = 0, lc = 0, cap = 0;
        ajoute_c(&liste, &ln, &lc, "", 0);
        if (!demande) {
            const char *s = p;
            for (;;) {
                size_t n = strlen(s), barres = 0;
                while (barres < n && s[n - 1 - barres] == '\\') barres++;
                ajoute_c(&liste, &ln, &lc, s, barres & 1 ? n - 1 : n);
                if (!(barres & 1) || !ed_ligne(e, &lu, &cap)) break;
                ajoute_c(&liste, &ln, &lc, "\n", 1);
                s = lu;
            }
        }
        e->global = 1; r = 0;
        char *cmd = NULL; size_t cc = 0;
        for (long j = 0; j < k && r >= 0; j++) {
            long i = 1; while (i <= e->n && e->l[i] != choisies[j]) i++;
            if (i > e->n) continue;
            e->cur = i;
            if (demande) {                  /* G et V : montre la ligne, lit sa commande */
                puts(e->l[i]); fflush(stdout);
                if (!ligne_de(stdin, &cmd, &cc)) break;
                if (!*cmd) continue;
                if (!strcmp(cmd, "&")) { if (!dernier) { r = ed_echec(e, "pas de commande precedente"); break; } }
                else { free(dernier); dernier = strdup(cmd); }
                r = ed_commande(e, dernier);
                continue;
            }
            e->suite = liste;
            if (!*liste) r = ed_commande(e, "p");
            while (r >= 0 && e->suite && ed_ligne(e, &cmd, &cc)) r = ed_commande(e, cmd);
            e->suite = NULL;
        }
        free(liste); free(lu); free(cmd); free(dernier);
        free(choisies); e->global = 0;
        return r;
    }
    if (c == 'a' || c == 'i' || c == 'c') {
        if (c == 'c' && a < 1) a = 1;
        ed_memorise(e);
        if (c == 'c') { if (e->n) ed_efface(e, a, b); ed_saisie(e, e->n ? a - 1 : 0); }
        else ed_saisie(e, c == 'i' && b ? b - 1 : b);
        return 0;
    }
    if (c == 's') {
        if (!a) return ed_echec(e, "adresse incorrecte");
        return ed_substitue(e, a, b, &p);
    }
    /* suffixes d'affichage */
    if (c && strchr("djlmnptku", c)) {
        if (c == 'k') {
            if (*p < 'a' || *p > 'z' || !b) return ed_echec(e, "marque incorrecte");
            e->marque[*p - 'a'] = b;
            return 0;
        }
    }
    if (c == 'p' || c == 'n' || c == 'l') {
        int num = c == 'n', liste = c == 'l';
        for (; *p == 'p' || *p == 'n' || *p == 'l'; p++) num |= *p == 'n', liste |= *p == 'l';
        return ed_montre(e, a, b, num, liste);
    }
    if (c == 'd') {
        if (!a) return ed_echec(e, "adresse incorrecte");
        ed_memorise(e); ed_efface(e, a, b);
        e->cur = a <= e->n ? a : e->n;
    } else if (c == 'j') {
        if (nb < 2) a = b, b = b + 1;
        if (a < 1 || b > e->n) return ed_echec(e, "adresse incorrecte");
        if (a < b) {
            size_t l = 1; for (long i = a; i <= b; i++) l += strlen(e->l[i]);
            char *t = malloc(l), *d = t;
            for (long i = a; i <= b; i++) { strcpy(d, e->l[i]); d += strlen(d); }
            ed_memorise(e); ed_efface(e, a, b); ed_insere(e, a - 1, t); e->cur = a;
        }
    } else if (c == 'm' || c == 't') {
        if ((r = ed_adresse(e, &p, &x)) <= 0 || !a) return ed_echec(e, "destination incorrecte");
        if (c == 'm' && x >= a && x < b) return ed_echec(e, "destination dans l'intervalle");
        long k = b - a + 1; char **t = malloc(k * sizeof *t);
        memcpy(t, e->l + a, k * sizeof *t);
        ed_memorise(e);
        if (c == 'm') { ed_efface(e, a, b); if (x >= b) x -= k; }
        for (long i = 0; i < k; i++) ed_insere(e, x + i, t[i]);
        e->cur = x + k; free(t);
    } else if (c == 'u') {
        if (!e->annulable) return ed_echec(e, "rien a annuler");
        char **v = e->ul; long n = e->un, cur = e->ucur;
        e->ul = NULL; int g = e->global; e->global = 0; ed_memorise(e); e->global = g;
        ed_place(e, n);
        if (n) memcpy(e->l + 1, v, n * sizeof *v);
        e->n = n; e->cur = cur; e->modifie = 1; free(v);
    } else if (c == '=') {
        printf("%ld\n", nb ? b : e->n);
    } else if (c == 'e' || c == 'E' || c == 'f' || c == 'r' || c == 'w') {
        int ajoute_ = c == 'w' && *p == 'q';
        if (ajoute_) p++;
        while (*p == ' ') p++;
        if (c == 'f') {
            if (*p) strncpy(e->nom, p, sizeof e->nom - 1);
            puts(e->nom);
            return 0;
        }
        if (*p == '!' && c != 'r' && c != 'w') return ed_echec(e, "commande shell non admise ici");
        const char *nom = *p ? p : e->nom;
        if (!*nom) return ed_echec(e, "pas de nom de fichier");
        if (*p && *p != '!' && (!e->nom[0] || c == 'e' || c == 'E')) strncpy(e->nom, p, sizeof e->nom - 1);
        if (c == 'r') { ed_memorise(e); return ed_lit(e, nom, nb ? b : e->n) < 0 ? -1 : 0; }
        if (c == 'w') {
            if (!nb) a = 1, b = e->n;
            if (ed_ecrit(e, nom, a, b, "w")) return -1;
            if (a <= 1 && b == e->n && *nom != '!') e->modifie = 0;
            return ajoute_;
        }
        if (c == 'e' && e->modifie) { e->modifie = 0; return ed_echec(e, "texte modifie non ecrit"); }
        e->n = 0; e->cur = 0; e->annulable = 0; memset(e->marque, 0, sizeof e->marque);
        long lu = ed_lit(e, e->nom, 0);
        e->modifie = 0;
        return lu < 0 ? -1 : 0;
    } else if (c == 'q' || c == 'Q') {
        if (c == 'q' && e->modifie) { e->modifie = 0; return ed_echec(e, "texte modifie non ecrit"); }
        return 1;
    } else if (c == 'H') {
        e->aide = !e->aide;
        if (e->aide && e->erreur) puts(e->erreur);
    } else if (c == '!') {
        fflush(stdout);
        if (system(p) < 0) return ed_echec(e, "commande impossible");
        if (!e->silence) puts("!");
        return 0;
    } else if (c == 'h') { if (e->erreur) puts(e->erreur); }
    else if (c == 'P') e->prompt = !e->prompt;
    else if (!c) {
        x = nb ? b : e->cur + 1;
        if (x < 1 || x > e->n) return ed_echec(e, "adresse incorrecte");
        return ed_montre(e, x, x, 0, 0);
    } else return ed_echec(e, "commande inconnue");
    if (*p == 'p' || *p == 'n' || *p == 'l') return ed_montre(e, e->cur, e->cur, *p == 'n', *p == 'l');
    return 0;
}
