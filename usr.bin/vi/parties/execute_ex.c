static void montre(int a, int b, int num, int lst)
{
    for (int i = a; i <= b && i < nb; i++) {
        if (visuel) endwin();
        if (num) printf("%6d  ", i + 1);
        if (lst) { for (const unsigned char *s = (void *)T[i].s; *s; s++) if (*s == '\t') printf("^I"); else if (*s < 32) printf("^%c", *s + 64); else putchar(*s); printf("$\n"); }
        else printf("%s\n", T[i].s);
        lig = i;
    }
    fflush(stdout);
}
static void attend_retour(void)
{
    printf("[Entree pour continuer]"); fflush(stdout);
    char c;
    struct termios t, u;
    int est = !tcgetattr(0, &t);
    if (est) { u = t; u.c_lflag &= ~(ICANON | ECHO); tcsetattr(0, TCSANOW, &u); }
    if (tete_t >= nfile_t) read(0, &c, 1);
    if (est) tcsetattr(0, TCSANOW, &t);
    printf("\n");
    clearok(curscr, TRUE);
}
static void quitte(int force)
{
    if (modifie && !force) { refus("modifications non enregistrees (:q! pour les abandonner)"); return; }
    if (!force && iliste + 1 < nliste) { static int prevenu; if (!prevenu++) { erreur_cmd = 1; dit("encore %d fichiers a editer", nliste - iliste - 1); return; } }
    termine = 1;
}
/* texte saisi apres a, i ou c, jusqu'a un "." seul */
static void saisie_ex(int apres)
{
    char l[1024];
    while (lit_ligne_ex(l, sizeof l, 0) >= 0 && strcmp(l, ".")) { photo(); insere_ligne(apres, l, strlen(l)); lig = apres++; }
}
static int commence(const char *mot, const char *complet, int mini) { int n = strlen(mot); return n >= mini && !strncmp(mot, complet, n); }
/* cherche nom dans le fichier "tags" (nom, fichier, adresse separes par des tabulations) */
static void va_etiquette(const char *nom)
{
    static char dernier[128];
    if (*nom) snprintf(dernier, sizeof dernier, "%.*s", (int)strcspn(nom, " \t"), nom);
    FILE *f = fopen("tags", "r");
    if (!f) { refus("pas de fichier tags"); return; }
    char l[1024], *cible = NULL, *ad = NULL;
    size_t n = strlen(dernier);
    while (n && fgets(l, sizeof l, f))
        if (!strncmp(l, dernier, n) && l[n] == '\t') {
            l[strcspn(l, "\n")] = 0;
            cible = l + n + 1; ad = strchr(cible, '\t');
            if (ad) *ad++ = 0;
            break;
        }
    fclose(f);
    if (!cible || !ad) { refus("etiquette introuvable"); return; }
    if (strcmp(cible, fichier)) ouvre(cible);
    int sens = *ad == '?' ? -1 : 1;
    if (*ad != '/' && *ad != '?') { int k = atoi(ad); if (k >= 1 && k <= nb) lig = k - 1; col = 0; return; }
    /* le motif de ctags est pris a la lettre, avec ^ et $ aux bouts */
    char m[512];
    size_t k = 0;
    char delim = *ad++;
    int debut = *ad == '^', fin = 0;
    if (debut) ad++;
    while (*ad && *ad != delim && k < sizeof m - 1) {
        if (*ad == '\\' && ad[1]) ad++;
        else if (*ad == '$' && ad[1] == delim) { fin = 1; break; }
        m[k++] = *ad++;
    }
    m[k] = 0;
    for (int i = sens > 0 ? 0 : nb - 1; i >= 0 && i < nb; i += sens) {
        const char *q = T[i].s, *t = debut ? (strncmp(q, m, k) ? NULL : q) : strstr(q, m);
        if (t && (!fin || !t[k])) { lig = i; col = 0; return; }
    }
    refus("etiquette introuvable dans le fichier");
}
static void execute_ex(char *cmd)
{
    const char *p = cmd;
    while (*p == ' ' || *p == ':') p++;
    if (*p == '"') return;
    int a = lig + 1, b, na = 0;
    if (*p == '%') { a = 1; b = nb; na = 2; p++; }
    else {
        if (adresse(&p, lig + 1, &a)) na = 1;
        b = a;
        while (*p == ',' || *p == ';') {
            int base = *p == ';' ? b : lig + 1;
            p++; a = b;
            if (!adresse(&p, base, &b)) b = base;
            na = 2;
        }
    }
    if (erreur_cmd) return;
    while (*p == ' ') p++;
    char mot[32]; int n = 0;
    if (isalpha(*p)) while (isalpha(*p) && n < 31) mot[n++] = *p++;
    else if (*p && strchr("!&<>=~", *p)) mot[n++] = *p++;
    mot[n] = 0;
    /* "k" et "s" peuvent coller leur argument */
    if (mot[0] == 'k' && n == 2) { p -= 1; mot[1] = 0; n = 1; }
    if (mot[0] == 's' && n > 1 && strchr("gp", mot[1])) { p -= n - 1; mot[1] = 0; n = 1; }
    int force = *p == '!' && mot[0] != '!';
    if (force) p++;
    while (*p == ' ') p++;
    if (na && (a < 0 || b < 0 || a > nb || b > nb || a > b)) { refus("adresse hors du fichier"); return; }
    int ia = a ? a - 1 : 0, ib = b ? b - 1 : 0;

    if (!mot[0]) {
        if (na) { lig = ib; col = 0; if (ex_mode) montre(lig, lig, o_nu, o_list); }
        else if (ex_mode && !*cmd && lig + 1 < nb) lig++, montre(lig, lig, o_nu, o_list);
        else if (*p) refus("commande inconnue");
        return;
    }
    if (commence(mot, "print", 1) || !strcmp(mot, "P")) montre(ia, ib, o_nu, o_list);
    else if (!strcmp(mot, "nu") || commence(mot, "number", 3)) montre(ia, ib, 1, o_list);
    else if (commence(mot, "list", 1)) montre(ia, ib, o_nu, 1);
    else if (!strcmp(mot, "=")) { if (ex_mode) printf("%d\n", na ? b : nb), fflush(stdout); else dit("%d", na ? b : nb); }
    else if (commence(mot, "delete", 1) || commence(mot, "yank", 1)) {
        if (!nb) return;
        int r = isalpha(*p) ? *p++ : 0;
        while (*p == ' ') p++;
        if (isdigit(*p)) { ia = ib; ib = ia + atoi(p) - 1; if (ib >= nb) ib = nb - 1; }
        if (mot[0] == 'y') range(r, texte_lignes(ia, ib), 1);
        else { photo(); range_retrait(r, texte_lignes(ia, ib), 1); retire_lignes(ia, ib - ia + 1); lig = ia < nb ? ia : nb ? nb - 1 : 0; col = 0; }
    } else if (commence(mot, "put", 2)) {
        int r = numero_reg(isalpha(*p) ? *p : 0), apres = na ? b : nb ? lig + 1 : 0;
        if (!reg[r].t) { refus("registre vide"); return; }
        photo();
        const char *t = reg[r].t;
        while (*t) { const char *f = strchr(t, '\n'); int k = f ? (int)(f - t) : (int)strlen(t); insere_ligne(apres, t, k); lig = apres++; t += k + (f != 0); }
    } else if (commence(mot, "copy", 2) || !strcmp(mot, "t") || commence(mot, "move", 1)) {
        int d; const char *q = p;
        if (!adresse(&q, lig + 1, &d) || d < 0 || d > nb) { refus("destination incorrecte"); return; }
        int k = ib - ia + 1;
        if (mot[0] == 'm' && d > ia && d <= ib) { refus("destination dans la zone deplacee"); return; }
        photo();
        char *t = texte_lignes(ia, ib), *s = t;
        if (mot[0] == 'm') { retire_lignes(ia, k); if (d > ib) d -= k; }
        while (*s) { char *f = strchr(s, '\n'); insere_ligne(d, s, f - s); lig = d++; s = f + 1; }
        free(t);
    } else if (commence(mot, "join", 1)) {
        if (!na || ia == ib) ib = ia + 1;
        if (ib >= nb) { refus("pas de ligne suivante"); return; }
        photo();
        for (int i = ib - ia; i; i--) {
            const char *s = T[ia + 1].s;
            if (!force) while (*s == ' ' || *s == '\t') s++;
            int k = lon(ia), blanc = !force && k && *s && T[ia].s[k - 1] != ' ' && *s != ')';
            T[ia].s = alloue(T[ia].s, k + strlen(s) + 2);
            if (blanc) T[ia].s[k++] = ' ';
            strcpy(T[ia].s + k, s);
            retire_lignes(ia + 1, 1);
        }
        lig = ia; col = 0;
    } else if (commence(mot, "substitute", 1)) substitue(ia, ib, p, 0);
    else if (!strcmp(mot, "&") || !strcmp(mot, "~")) substitue(ia, ib, p, 1);
    else if (commence(mot, "global", 1) || !strcmp(mot, "v")) {
        int inverse = mot[0] == 'v' || force, d = *p;
        if (!na) ia = 0, ib = nb - 1;
        if (!d || isalnum(d)) { refus("motif attendu"); return; }
        char m[256], suite[512]; regex_t r;
        p = lit_motif(p + 1, d, m, sizeof m);
        snprintf(suite, sizeof suite, "%s", *p ? p : "p");
        if (compile(&r, m)) return;
        for (int i = 0; i < nb; i++) T[i].choisie = i >= ia && i <= ib && (!regexec(&r, T[i].s, 0, NULL, 0)) != inverse;
        regfree(&r);
        photo();
        for (int i = 0; i < nb && !termine && !interrompu; i++) {
            if (!T[i].choisie) continue;
            T[i].choisie = 0; lig = i; col = 0;
            char c[512]; strcpy(c, suite);
            execute_ex(c);
            erreur_cmd = 0;
            i = -1;                          /* les lignes ont pu bouger */
        }
    } else if (commence(mot, "append", 1) || commence(mot, "insert", 1) || commence(mot, "change", 1)) {
        int apres = na ? b : nb ? lig + 1 : 0;
        if (mot[0] == 'i') apres = apres ? apres - 1 : 0;
        if (mot[0] == 'c' && nb) { photo(); range_retrait(0, texte_lignes(ia, ib), 1); retire_lignes(ia, ib - ia + 1); apres = ia; }
        saisie_ex(apres);
    } else if (commence(mot, "mark", 2) || !strcmp(mot, "k")) {
        if (!islower(*p) || !nb) { refus("marque incorrecte"); return; }
        for (int i = 0; i < nb; i++) T[i].marques &= ~(1u << (*p - 'a'));
        T[ib].marques |= 1u << (*p - 'a');
    } else if (commence(mot, "undo", 1)) annule();
    else if (!strcmp(mot, "<") || !strcmp(mot, ">")) {
        if (!nb) return;
        photo();
        for (int i = ia; i <= ib; i++) {
            int k = 0, x = 0;
            while (T[i].s[k] == ' ' || T[i].s[k] == '\t') x += largeur_de((unsigned char)T[i].s[k], x), k++;
            if (!T[i].s[k]) continue;
            x += mot[0] == '>' ? o_sw : -o_sw;
            if (x < 0) x = 0;
            char *s = alloue(NULL, x + strlen(T[i].s + k) + 1); int j = 0;
            while (x >= o_ts) s[j++] = '\t', x -= o_ts;
            while (x--) s[j++] = ' ';
            strcpy(s + j, T[i].s + k);
            free(T[i].s); T[i].s = s;
        }
        lig = ib; col = 0;
    } else if (!strcmp(mot, "!")) {
        char c[512]; int k = 0;
        for (const char *s = p; *s && k < 500; s++) {
            if (*s == '!' && (s == p || s[-1] != '\\')) { k += snprintf(c + k, sizeof c - k, "%s", dernier_filtre); }
            else if (*s == '%') k += snprintf(c + k, sizeof c - k, "%s", fichier);
            else c[k++] = *s;
        }
        c[k < 511 ? k : 511] = 0;
        snprintf(dernier_filtre, sizeof dernier_filtre, "%s", c);
        if (na) filtre(ia, ib, c);
        else {
            if (visuel) endwin();
            lance(c, NULL, NULL);
            if (visuel) attend_retour(); else if (!silencieux) printf("!\n");
        }
    } else if (commence(mot, "read", 1)) {
        int apres = na ? b : nb ? lig + 1 : 0;
        if (*p == '!') filtre(apres - 1, apres - 2, p + 1);
        else {
            const char *nom = *p ? p : fichier;
            photo();
            int avant = nb; long t = lit_fichier(nom, apres);
            if (t < 0) { erreur_cmd = 1; dit("%s: %s", nom, strerror(errno)); return; }
            lig = apres + nb - avant - 1; if (lig < 0) lig = 0;
            dit("\"%s\" %d lignes, %ld caracteres", nom, nb - avant, t);
        }
    } else if (commence(mot, "write", 1) || !strcmp(mot, "wq") || commence(mot, "xit", 1) || commence(mot, "exit", 3)) {
        int sortir = !strcmp(mot, "wq") || mot[0] == 'x' || mot[0] == 'e';
        if (!na) ia = 0, ib = nb - 1;
        if (*p == '!' && !force) {
            char e[] = "/tmp/viXXXXXX"; int f = mkstemp(e);
            if (f < 0) { refus("fichier temporaire impossible"); return; }
            ecrit_fd(f, ia, ib); close(f);
            if (visuel) endwin();
            lance(p + 1, e, NULL); unlink(e);
            if (visuel) attend_retour();
            return;
        }
        int ajout = p[0] == '>' && p[1] == '>';
        if (ajout) { p += 2; while (*p == ' ') p++; }
        const char *nom = *p ? p : fichier;
        if ((mot[0] == 'x' || mot[0] == 'e') && !modifie && !*p) { quitte(force); return; }
        if (!fichier[0] && *p) snprintf(fichier, sizeof fichier, "%s", p);
        if (ecrit_fichier(nom, ia, ib, ajout, force)) return;
        if (sortir) quitte(force);
    } else if (commence(mot, "quit", 1)) quitte(force);
    else if (commence(mot, "edit", 1)) {
        if (modifie && !force) { refus("modifications non enregistrees (:e! pour les abandonner)"); return; }
        char nom[PATH_MAX]; int aller = 0;
        if (*p == '+') { p++; aller = isdigit(*p) ? (int)strtol(p, (char **)&p, 10) : -1; while (*p == ' ') p++; }
        snprintf(nom, sizeof nom, "%s", *p == '#' ? autre : *p ? p : fichier);
        ouvre(nom);
        lig = aller < 0 ? nb - 1 : aller ? aller - 1 : 0;
        if (lig >= nb || lig < 0) lig = nb ? nb - 1 : 0;
    } else if (commence(mot, "next", 1) || commence(mot, "rewind", 3)) {
        if (modifie && !force) { refus("modifications non enregistrees"); return; }
        if (mot[0] == 'n') { if (iliste + 1 >= nliste) { refus("plus de fichier a editer"); return; } iliste++; }
        else iliste = 0;
        if (nliste) ouvre(liste[iliste]);
    } else if (commence(mot, "tag", 2)) {
        if (modifie && !force) { refus("modifications non enregistrees"); return; }
        va_etiquette(p);
    } else if (commence(mot, "file", 1)) {
        if (*p) { strcpy(autre, fichier); snprintf(fichier, sizeof fichier, "%s", p); }
        dit("\"%s\"%s ligne %d sur %d", fichier, modifie ? " [modifie]" : "", nb ? lig + 1 : 0, nb);
    } else if (commence(mot, "set", 2)) regle(p);
    else if (commence(mot, "shell", 2)) { if (visuel) endwin(); lance("sh", NULL, NULL); if (visuel) clearok(curscr, TRUE); }
    else if (commence(mot, "visual", 2) || commence(mot, "open", 1)) {
        if (!ex_mode) { ouvre(*p ? p : fichier); return; }
        ex_mode = 0;
    } else if (commence(mot, "cd", 2) || commence(mot, "chdir", 3)) { const char *d = *p ? p : getenv("HOME"); if (!d || chdir(d)) refus("dossier inaccessible"); }
    else refus("commande inconnue");
}
