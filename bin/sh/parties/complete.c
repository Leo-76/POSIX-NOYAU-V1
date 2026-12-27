static void execute_entree(struct entree *e)
{
    struct noeud *n;
    while (!retour && analyse_ligne(e, &n)) {
        execute(n);
        if (e->erreur && !interactif) quitte(2);
    }
}
static void execute_texte(const char *s)
{
    struct entree e; memset(&e, 0, sizeof e);
    e.fd = -1; e.texte = s;
    execute_entree(&e);
}
static int execute_fichier(const char *chemin)
{
    int fd = open(chemin, O_RDONLY);
    if (fd < 0) return -1;
    int haut = fcntl(fd, F_DUPFD, 10);
    if (haut >= 0) { close(fd); fd = haut; fcntl(fd, F_SETFD, FD_CLOEXEC); }
    struct entree e; memset(&e, 0, sizeof e);
    e.fd = fd;
    execute_entree(&e);
    close(fd);
    return 0;
}

/* ---------- edition de ligne ---------- */
static const char *invite_courante = "";
static void redessine(const char *l, int n, int pos, int *affiche, int *ou)
{
    for (int i = 0; i < *ou; i++) write(1, "\b", 1);
    write(1, l, n);
    int efface = *affiche > n ? *affiche - n : 0;
    for (int i = 0; i < efface; i++) write(1, " ", 1);
    for (int i = n + efface; i > pos; i--) write(1, "\b", 1);
    *affiche = n; *ou = pos;
}
static void complete(char *l, int *n, int *pos, int cap)
{
    int d = *pos;
    while (d && !strchr(" ;|&<>", l[d - 1])) d--;
    int premier = 1;
    for (int i = d - 1; i >= 0; i--) { if (l[i] != ' ') { premier = strchr(";|&", l[i]) != NULL; break; } }
    char mot[PATH_MAX], dir[PATH_MAX] = ".";
    int lm = *pos - d; if (lm >= PATH_MAX) return;
    memcpy(mot, l + d, lm); mot[lm] = 0;
    char *barre = strrchr(mot, '/');
    const char *debut = barre ? barre + 1 : mot;
    if (barre) { int k = barre - mot + 1; memcpy(dir, mot, k); dir[k] = 0; }
    else if (premier) strcpy(dir, "/bin");
    size_t ld = strlen(debut);
    struct liste trouves = { 0 };
    DIR *r = opendir(dir); struct dirent *e;
    while (r && (e = readdir(r))) {
        if (e->d_name[0] == '.' && debut[0] != '.') continue;
        if (!strncmp(e->d_name, debut, ld)) pousse(&trouves, copie(e->d_name, strlen(e->d_name)));
    }
    if (r) closedir(r);
    if (premier && !barre) for (int i = 0; internes[i]; i++) if (!strncmp(internes[i], debut, ld)) {
        int deja = 0;
        for (int k = 0; k < trouves.n; k++) deja |= !strcmp(trouves.v[k], internes[i]);
        if (!deja) pousse(&trouves, copie(internes[i], strlen(internes[i])));
    }
    if (!trouves.n) { write(1, "\a", 1); goto fin; }
    size_t commun = strlen(trouves.v[0]);
    for (int i = 1; i < trouves.n; i++) { size_t k = 0; while (k < commun && trouves.v[i][k] == trouves.v[0][k]) k++; commun = k; }
    char ajout[PATH_MAX]; int la = 0;
    for (size_t k = ld; k < commun; k++) ajout[la++] = trouves.v[0][k];
    if (trouves.n == 1) {
        char chemin[PATH_MAX]; struct stat s;
        snprintf(chemin, sizeof chemin, "%s%s%s", dir, dir[strlen(dir) - 1] == '/' ? "" : "/", trouves.v[0]);
        ajout[la++] = !stat(chemin, &s) && S_ISDIR(s.st_mode) ? '/' : ' ';
    }
    if (la && *n + la < cap) {
        memmove(l + *pos + la, l + *pos, *n - *pos);
        memcpy(l + *pos, ajout, la);
        *n += la; *pos += la;
    } else if (!la && trouves.n > 1) {
        qsort(trouves.v, trouves.n, sizeof *trouves.v, trie);
        write(1, "\n", 1);
        for (int i = 0; i < trouves.n; i++) printf("%s  ", trouves.v[i]);
        write(1, "\n", 1);
        printf("%s", invite_courante);
        write(1, l, *pos);
    }
fin:
    for (int i = 0; i < trouves.n; i++) free(trouves.v[i]);
    free(trouves.v);
}
