/* ---------- arbres de fichiers : find, du ---------- */
/* parcours de find et du : 0 = liens non suivis (defaut, -P), 1 = -H, 2 = -L */
static int parc_suivre;
static struct { unsigned long dev, ino; } parc_pile[64];
static int parc_etat(const char *chemin, int niveau, struct stat *s)
{
    if ((parc_suivre == 2 || (parc_suivre == 1 && !niveau)) && !stat(chemin, s)) return 0;
    return lstat(chemin, s);
}
/* un lien suivi peut remonter vers un ancetre : ne pas tourner en rond */
static int parc_entre(const char *chemin, int niveau, const struct stat *s)
{
    if (niveau >= 64) return 0;
    for (int i = 0; i < niveau; i++)
        if (parc_pile[i].dev == s->st_dev && parc_pile[i].ino == s->st_ino) { dprintf(2, "%s: boucle de liens symboliques\n", chemin); erreur = 1; return 0; }
    parc_pile[niveau].dev = s->st_dev; parc_pile[niveau].ino = s->st_ino;
    return 1;
}
/* find [-H|-L] chemin... [expression] : l'expression est lue en un arbre, puis jouee sur chaque fichier */
struct noeud {
    int genre;                          /* 'a' et, 'o' ou, '!' non, sinon la primaire */
    struct noeud *g, *d;
    const char *motif;
    long n; int sens;                   /* comparaison numerique : +1 plus, -1 moins, 0 egal */
    char **cmd; int ncmd;
    char **lot; int nlot; size_t octets; /* -exec ... {} + : les chemins en attente */
    struct noeud *suivant;              /* les -exec + a vider a la fin */
};
static struct { int action, profondeur, meme, erreur_exec; time_t debut; struct noeud *lots; char **av; int i, ac; } F;
enum { FI_NAME = 256, FI_INAME, FI_PATH, FI_TYPE, FI_LINKS, FI_USER, FI_GROUP, FI_NOUSER, FI_NOGROUP, FI_SIZE, FI_PERM, FI_MTIME, FI_ATIME,
       FI_CTIME, FI_NEWER, FI_INUM, FI_PRUNE, FI_PRINT, FI_PRINT0, FI_EXEC, FI_LOT, FI_OK, FI_VRAI };
static struct noeud *find_noeud(int genre, struct noeud *g, struct noeud *d)
{
    struct noeud *n = calloc(1, sizeof *n);
    if (!n) exit(2);
    n->genre = genre; n->g = g; n->d = d;
    return n;
}
static void find_faute(const char *quoi, const char *a) { dprintf(2, "find: %s%s%s\n", quoi, a ? " : " : "", a ? a : ""); exit(2); }
static const char *find_valeur(const char *primaire) { if (F.i >= F.ac) find_faute("valeur manquante apres", primaire); return F.av[F.i++]; }
static void find_nombre(struct noeud *n, const char *t)
{
    const char *v = t;
    char *f;
    n->sens = *t == '+' ? 1 : *t == '-' ? -1 : 0;
    if (n->sens) t++;
    n->n = strtol(t, &f, 10);
    if (!isdigit((unsigned char)*t) || (*f && strcmp(f, "c"))) find_faute("nombre incorrect", v);
}
static struct noeud *find_ou(void);
static struct noeud *find_primaire(void)
{
    static const struct { const char *nom; int genre; } t[] = {
        { "-name", FI_NAME }, { "-iname", FI_INAME }, { "-path", FI_PATH }, { "-type", FI_TYPE }, { "-links", FI_LINKS },
        { "-user", FI_USER }, { "-group", FI_GROUP }, { "-nouser", FI_NOUSER }, { "-nogroup", FI_NOGROUP }, { "-size", FI_SIZE },
        { "-perm", FI_PERM }, { "-mtime", FI_MTIME }, { "-atime", FI_ATIME }, { "-ctime", FI_CTIME }, { "-newer", FI_NEWER },
        { "-inum", FI_INUM }, { "-prune", FI_PRUNE }, { "-print", FI_PRINT }, { "-print0", FI_PRINT0 }, { "-exec", FI_EXEC }, { "-ok", FI_OK } };
    const char *a = find_valeur("l'expression");
    if (!strcmp(a, "(")) {
        struct noeud *n = find_ou();
        if (F.i >= F.ac || strcmp(F.av[F.i++], ")")) find_faute("parenthese non fermee", NULL);
        return n;
    }
    if (!strcmp(a, "!")) return find_noeud('!', find_primaire(), NULL);
    if (!strcmp(a, "-depth")) { F.profondeur = 1; return find_noeud(FI_VRAI, NULL, NULL); }
    if (!strcmp(a, "-xdev") || !strcmp(a, "-mount")) { F.meme = 1; return find_noeud(FI_VRAI, NULL, NULL); }
    int k = 0, nb = sizeof t / sizeof *t;
    while (k < nb && strcmp(a, t[k].nom)) k++;
    if (k == nb) { dprintf(2, "find: %s non pris en charge\n", a); exit(2); }
    struct noeud *n = find_noeud(t[k].genre, NULL, NULL);
    const char *v;
    switch (n->genre) {
    case FI_NAME: case FI_INAME: case FI_PATH: n->motif = find_valeur(a); break;
    case FI_TYPE:
        v = find_valeur(a);
        if (!*v || v[1] || !strchr("bcdlpfs", *v)) find_faute("type inconnu", v);
        n->n = *v; break;
    case FI_LINKS: case FI_SIZE: case FI_MTIME: case FI_ATIME: case FI_CTIME: case FI_INUM:
        v = find_valeur(a); find_nombre(n, v);
        if (n->genre == FI_SIZE && v[strlen(v) - 1] == 'c') n->motif = "c";
        break;
    case FI_USER: case FI_GROUP: {
        v = find_valeur(a);
        struct passwd *p = n->genre == FI_USER ? getpwnam(v) : NULL;
        struct group *g = n->genre == FI_GROUP ? getgrnam(v) : NULL;
        char *f;
        if (p) n->n = p->pw_uid; else if (g) n->n = g->gr_gid;
        else { n->n = strtol(v, &f, 10); if (!*v || *f) find_faute(n->genre == FI_USER ? "utilisateur inconnu" : "groupe inconnu", v); }
        break;
    }
    case FI_PERM: {
        v = find_valeur(a);
        mode_t m;
        if (*v == '-') n->sens = 1, v++;
        if (lit_mode(v, 0, 0, &m)) find_faute("droits incorrects", v);
        n->n = m; break;
    }
    case FI_NEWER: {
        struct stat s;
        v = find_valeur(a);
        if (stat(v, &s)) find_faute("fichier introuvable", v);
        n->n = s.st_mtime; break;
    }
    case FI_PRINT: case FI_PRINT0: F.action = 1; break;
    case FI_EXEC: case FI_OK:
        F.action = 1;
        n->cmd = F.av + F.i;
        for (;; F.i++, n->ncmd++) {
            if (F.i >= F.ac) find_faute("commande non terminee par ;", a);
            if (!strcmp(F.av[F.i], ";")) break;
            if (n->genre == FI_EXEC && !strcmp(F.av[F.i], "+") && n->ncmd && !strcmp(F.av[F.i - 1], "{}")) {
                n->genre = FI_LOT; n->ncmd--; n->suivant = F.lots; F.lots = n;
                break;
            }
        }
        F.i++;
        if (!n->ncmd) find_faute("commande absente", a);
        break;
    }
    return n;
}
static struct noeud *find_et(void)
{
    struct noeud *n = find_primaire();
    while (F.i < F.ac && strcmp(F.av[F.i], "-o") && strcmp(F.av[F.i], ")")) {
        if (!strcmp(F.av[F.i], "-a")) F.i++;
        n = find_noeud('a', n, find_primaire());
    }
    return n;
}
static struct noeud *find_ou(void)
{
    struct noeud *n = find_et();
    while (F.i < F.ac && !strcmp(F.av[F.i], "-o")) { F.i++; n = find_noeud('o', n, find_et()); }
    return n;
}
static int find_lance(char **v)
{
    int e = 0;
    fflush(stdout);
    pid_t p = fork();
    if (p < 0) { echec("fork"); return 1; }
    if (!p) { execvp(v[0], v); echec(v[0]); _exit(127); }
    if (waitpid(p, &e, 0) < 0) return 1;
    return !WIFEXITED(e) || WEXITSTATUS(e);
}
static void find_vide(struct noeud *n)
{
    if (!n->nlot) return;
    char **v = malloc((n->ncmd + n->nlot + 1) * sizeof *v);
    if (!v) exit(2);
    memcpy(v, n->cmd, n->ncmd * sizeof *v);
    memcpy(v + n->ncmd, n->lot, n->nlot * sizeof *v);
    v[n->ncmd + n->nlot] = 0;
    if (find_lance(v)) F.erreur_exec = 1;
    for (int k = 0; k < n->nlot; k++) free(n->lot[k]);
    n->nlot = 0; n->octets = 0; free(v);
}
/* -n, n, +n */
static int find_compare(long v, const struct noeud *n) { return n->sens > 0 ? v > n->n : n->sens < 0 ? v < n->n : v == n->n; }
static int find_joue(struct noeud *n, const char *chemin, const struct stat *s, int *elague)
{
    const char *base = strrchr(chemin, '/'); base = base && base[1] ? base + 1 : chemin;
    switch (n->genre) {
    case 'a': return find_joue(n->g, chemin, s, elague) && find_joue(n->d, chemin, s, elague);
    case 'o': return find_joue(n->g, chemin, s, elague) || find_joue(n->d, chemin, s, elague);
    case '!': return !find_joue(n->g, chemin, s, elague);
    case FI_NAME: return !fnmatch(n->motif, base, 0);
    case FI_INAME: {
        char m[NAME_MAX * 2], b[PATH_MAX]; size_t k;
        for (k = 0; n->motif[k] && k < sizeof m - 1; k++) m[k] = tolower((unsigned char)n->motif[k]);
        m[k] = 0;
        for (k = 0; base[k] && k < sizeof b - 1; k++) b[k] = tolower((unsigned char)base[k]);
        b[k] = 0;
        return !fnmatch(m, b, 0);
    }
    case FI_PATH: return !fnmatch(n->motif, chemin, 0);
    case FI_TYPE: return n->n == 'f' ? S_ISREG(s->st_mode) : n->n == 'd' ? S_ISDIR(s->st_mode) : n->n == 'p' ? S_ISFIFO(s->st_mode)
                      : n->n == 'l' ? S_ISLNK(s->st_mode) : n->n == 'c' ? S_ISCHR(s->st_mode) : n->n == 'b' ? S_ISBLK(s->st_mode) : S_ISSOCK(s->st_mode);
    case FI_LINKS: return find_compare(s->st_nlink, n);
    case FI_INUM: return find_compare(s->st_ino, n);
    case FI_USER: return s->st_uid == (uid_t)n->n;
    case FI_GROUP: return s->st_gid == (gid_t)n->n;
    case FI_NOUSER: return !getpwuid(s->st_uid);
    case FI_NOGROUP: return !getgrgid(s->st_gid);
    case FI_SIZE: return find_compare(n->motif ? (long)s->st_size : (long)((s->st_size + 511) / 512), n);
    case FI_PERM: return n->sens ? (s->st_mode & n->n) == (mode_t)n->n : (s->st_mode & 07777) == (mode_t)n->n;
    case FI_MTIME: return find_compare((F.debut - s->st_mtime) / 86400, n);
    case FI_ATIME: return find_compare((F.debut - s->st_atime) / 86400, n);
    case FI_CTIME: return find_compare((F.debut - s->st_ctime) / 86400, n);
    case FI_NEWER: return s->st_mtime > n->n;
    case FI_PRUNE: *elague = 1; return 1;
    case FI_PRINT: puts(chemin); return 1;
    case FI_PRINT0: fputs(chemin, stdout); putchar(0); return 1;
    case FI_LOT:
        if (!n->lot && !(n->lot = malloc(512 * sizeof *n->lot))) exit(2);
        n->lot[n->nlot++] = strdup(chemin); n->octets += strlen(chemin) + 1;
        if (n->nlot == 500 || n->octets > 32768) find_vide(n);
        return 1;
    case FI_EXEC: case FI_OK: {
        char **v = malloc((n->ncmd + 1) * sizeof *v);
        if (!v) exit(2);
        for (int k = 0; k < n->ncmd; k++) v[k] = strcmp(n->cmd[k], "{}") ? n->cmd[k] : (char *)chemin;
        v[n->ncmd] = 0;
        int oui_ = 1;
        if (n->genre == FI_OK) {
            char c = 0, premier = 0;
            fflush(stdout);
            dprintf(2, "< %s ... %s > ? ", v[0], chemin);
            while (read(0, &c, 1) == 1 && c != '\n') if (!premier) premier = c;
            oui_ = premier == 'y' || premier == 'Y' || premier == 'o' || premier == 'O';
        }
        int r = oui_ && !find_lance(v);
        free(v);
        return r;
    }
    }
    return 1;
}
static void find_dans(const char *chemin, struct noeud *expr, unsigned long dev, int niveau)
{
    struct stat s;
    int elague = 0;
    if (parc_etat(chemin, niveau, &s)) { echec(chemin); return; }
    if (!niveau) dev = s.st_dev;
    if (!F.profondeur) {
        if (find_joue(expr, chemin, &s, &elague) && !F.action) puts(chemin);
    }
    if (S_ISDIR(s.st_mode) && !elague && !(F.meme && s.st_dev != dev) && parc_entre(chemin, niveau, &s)) {
        DIR *d = opendir(chemin);
        struct lignes t = { 0 }; struct dirent *e;
        if (!d) echec(chemin);
        while (d && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
            char p[PATH_MAX];
            snprintf(p, sizeof p, "%s%s%s", chemin, chemin[strlen(chemin) - 1] == '/' ? "" : "/", e->d_name);
            if (t.n == t.cap) { t.cap = t.cap * 2 + 16; t.v = realloc(t.v, t.cap * sizeof *t.v); }
            t.v[t.n++] = strdup(p);
        }
        if (d) closedir(d);
        for (int i = 0; i < t.n; i++) { find_dans(t.v[i], expr, dev, niveau + 1); free(t.v[i]); }
        free(t.v);
    }
    if (F.profondeur && find_joue(expr, chemin, &s, &elague) && !F.action) puts(chemin);
}
static int fait_find(int ac, char **av)
{
    int i = 1;
    for (; i < ac && (!strcmp(av[i], "-H") || !strcmp(av[i], "-L") || !strcmp(av[i], "-P")); i++)
        parc_suivre = av[i][1] == 'H' ? 1 : av[i][1] == 'L' ? 2 : 0;
    int debut = i;
    while (i < ac && !(av[i][0] == '-' && av[i][1]) && strcmp(av[i], "!") && strcmp(av[i], "(")) i++;
    int fin = i;
    F.av = av; F.ac = ac; F.i = i; F.debut = time(NULL);
    struct noeud *expr = i < ac ? find_ou() : find_noeud(FI_VRAI, NULL, NULL);
    if (F.i < ac) find_faute("expression incorrecte", av[F.i]);
    if (fin == debut) find_dans(".", expr, 0, 0);
    for (int k = debut; k < fin; k++) find_dans(av[k], expr, 0, 0);
    for (struct noeud *n = F.lots; n; n = n->suivant) find_vide(n);
    return erreur || F.erreur_exec;
}
