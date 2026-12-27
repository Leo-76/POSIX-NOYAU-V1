/* ulimit, hash et fc, internes au shell */

/* ---------- ulimit [-HSf] [blocs|unlimited] : taille de fichier en blocs de 512 octets ---------- */
static int fait_ulimit(int ac, char **av)
{
    int i = 1, dure = 0, douce = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'H') dure = 1; else if (*o == 'S') douce = 1;
            else if (*o != 'f') { dprintf(2, "ulimit: seule la limite de taille de fichier (-f) existe\n"); return 2; }
        }
    }
    struct rlimit l;
    if (getrlimit(RLIMIT_FSIZE, &l)) { perror("ulimit"); return 1; }
    if (i >= ac) {
        rlim_t v = dure && !douce ? l.rlim_max : l.rlim_cur;
        if (v == RLIM_INFINITY) puts("unlimited"); else printf("%lu\n", v / 512);
        return 0;
    }
    rlim_t v = RLIM_INFINITY;
    if (strcmp(av[i], "unlimited")) {
        char *f; long n = strtol(av[i], &f, 10);
        if (!*av[i] || *f || n < 0) { dprintf(2, "ulimit: nombre incorrect : %s\n", av[i]); return 2; }
        v = (rlim_t)n * 512;
    }
    if (!dure && !douce) dure = douce = 1;
    if (douce) l.rlim_cur = v;
    if (dure) l.rlim_max = v;
    if (l.rlim_cur > l.rlim_max && !douce) l.rlim_cur = l.rlim_max;
    if (setrlimit(RLIMIT_FSIZE, &l)) { perror("ulimit"); return 1; }
    return 0;
}

/* ---------- hash : emplacements retenus des commandes externes ---------- */
static struct memo { char *nom, *chemin; struct memo *suiv; } *memos;
static void oublie_tout(void)
{
    while (memos) { struct memo *m = memos; memos = m->suiv; free(m->nom); free(m->chemin); free(m); }
}
static void oublie_memos(void) { oublie_tout(); }
static const char *retenu(const char *nom)
{
    for (struct memo *m = memos; m; m = m->suiv) if (!strcmp(m->nom, nom)) return m->chemin;
    return NULL;
}
static int retient(const char *nom)
{
    if (strchr(nom, '/') || retenu(nom)) return 1;
    const char *p = lit_var("PATH"); if (!p) p = "/bin";
    while (*p) {
        char c[PATH_MAX]; int k = 0;
        while (*p && *p != ':') { if (k < PATH_MAX - 2) c[k++] = *p; p++; }
        if (*p) p++;
        if (!k) c[k++] = '.';
        snprintf(c + k, sizeof c - k, "/%s", nom);
        struct stat s;
        if (!access(c, X_OK) && !stat(c, &s) && S_ISREG(s.st_mode)) {
            struct memo *m = alloue(sizeof *m);
            m->nom = copie(nom, strlen(nom)); m->chemin = copie(c, strlen(c)); m->suiv = memos; memos = m;
            return 1;
        }
    }
    return 0;
}
static int fait_hash(int ac, char **av)
{
    int i = 1, r = 0;
    if (i < ac && !strcmp(av[i], "-r")) { oublie_tout(); i++; }
    else if (ac == 1) for (struct memo *m = memos; m; m = m->suiv) printf("%s\n", m->chemin);
    if (i < ac && !strcmp(av[i], "--")) i++;
    for (; i < ac; i++) {
        if (est_interne(av[i]) || cherche_fonction(av[i])) continue;
        if (!retient(av[i])) { dprintf(2, "hash: %s : introuvable\n", av[i]); r = 1; }
    }
    return r;
}

/* ---------- fc : relister, corriger et relancer l'historique ---------- */
/* designation d'une ligne : numero, -n (n lignes avant) ou debut de commande ; rend l'indice ou -1 */
static int fc_indice(const char *s, int dernier)
{
    char *f; long n = strtol(s, &f, 10);
    if (*s && !*f) {
        long i = n < 0 ? dernier + 1 + n : n - 1;
        return i < 0 ? 0 : i > dernier ? dernier : (int)i;
    }
    for (int i = dernier; i >= 0; i--) if (!strncmp(hist[i], s, strlen(s))) return i;
    return -1;
}
/* la ligne "fc ..." est remplacee dans l'historique par ce qu'elle relance */
static int fc_relance(const char *texte)
{
    static int profondeur;
    if (profondeur > 3) { dprintf(2, "fc: trop de relances\n"); return 1; }
    if (nhist) {
        free(hist[nhist - 1]);
        size_t n = strlen(texte); while (n && texte[n - 1] == '\n') n--;
        hist[nhist - 1] = copie(texte, n);
    }
    dprintf(2, "%s\n", texte);
    profondeur++; execute_texte(texte); profondeur--;
    return statut;
}
static int fait_fc(int ac, char **av)
{
    static const char *u = "fc [-r] [-e editeur] [premier [dernier]] | fc -l [-nr] [premier [dernier]] | fc -s [vieux=neuf] [premier]";
    int i = 1, liste = 0, sans = 0, envers = 0, direct = 0;
    const char *editeur = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1] && !isdigit(av[i][1]); i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'l') liste = 1; else if (*o == 'n') sans = 1; else if (*o == 'r') envers = 1; else if (*o == 's') direct = 1;
            else if (*o == 'e') {
                editeur = o[1] ? o + 1 : ++i < ac ? av[i] : NULL;
                if (!editeur) { dprintf(2, "usage: %s\n", u); return 2; }
                break;
            } else { dprintf(2, "usage: %s\n", u); return 2; }
        }
    }
    int dernier = nhist - 2;            /* la derniere ligne est la commande fc elle-meme */
    if (dernier < 0) { dprintf(2, "fc: historique vide\n"); return 1; }
    if (direct) {
        const char *remplace = i < ac && strchr(av[i], '=') ? av[i++] : NULL;
        int k = i < ac ? fc_indice(av[i], dernier) : dernier;
        if (k < 0) { dprintf(2, "fc: ligne introuvable\n"); return 1; }
        struct tampon t = { 0 }; ajoute_s(&t, "");
        const char *l = hist[k];
        if (remplace) {
            const char *egal = strchr(remplace, '=');
            char *vieux = copie(remplace, egal - remplace);
            const char *o = *vieux ? strstr(l, vieux) : NULL;
            if (o) { while (l < o) ajoute(&t, *l++); ajoute_s(&t, egal + 1); l += strlen(vieux); }
            free(vieux);
        }
        ajoute_s(&t, l);
        int r = fc_relance(t.s); free(t.s);
        return r;
    }
    int a = liste ? (dernier > 15 ? dernier - 15 : 0) : dernier, b = liste ? dernier : -1;
    if (i < ac) a = fc_indice(av[i++], dernier);
    if (i < ac) b = fc_indice(av[i], dernier);
    if (b == -1) b = a;
    if (a < 0 || b < 0) { dprintf(2, "fc: ligne introuvable\n"); return 1; }
    if (a > b) { int t = a; a = b; b = t; envers = !envers; }
    if (liste) {
        for (int k = a; k <= b; k++) {
            int j = envers ? a + b - k : k;
            if (sans) printf("\t%s\n", hist[j]); else printf("%d\t%s\n", j + 1, hist[j]);
        }
        return 0;
    }
    char nom[] = "/tmp/fcXXXXXX";
    int fd = mkstemp(nom);
    if (fd < 0) { perror("fc"); return 1; }
    for (int k = a; k <= b; k++) { int j = envers ? a + b - k : k; write(fd, hist[j], strlen(hist[j])); write(fd, "\n", 1); }
    close(fd);
    if (!editeur) editeur = lit_var("FCEDIT");
    if (!editeur || !*editeur) editeur = "ed";
    char cmd[PATH_MAX + 64];
    snprintf(cmd, sizeof cmd, "%s %s", editeur, nom);
    execute_texte(cmd);
    int r = statut;
    if (!r) {
        struct tampon t = { 0 }; ajoute_s(&t, "");
        fd = open(nom, O_RDONLY);
        char c; while (fd >= 0 && read(fd, &c, 1) == 1) ajoute(&t, c);
        if (fd >= 0) close(fd);
        r = *t.s ? fc_relance(t.s) : 0;
        free(t.s);
    }
    unlink(nom);
    return r;
}
