/* ls, cp, rm et mv d'apres POSIX.1-2017. Liens symboliques : rm et mv agissent sur le lien,
   ls et cp le suivent ou non selon -H, -L, -P, -R. */

static char *joint(const char *d, const char *n)
{
    size_t a = strlen(d), b = strlen(n);
    char *p = malloc(a + b + 2);
    if (!p) exit(2);
    memcpy(p, d, a);
    if (a && d[a - 1] != '/') p[a++] = '/';
    memcpy(p + a, n, b + 1);
    return p;
}
static const char *dernier(const char *p)
{
    static char t[NAME_MAX + 1];
    size_t f = strlen(p);
    while (f > 1 && p[f - 1] == '/') f--;
    size_t d = f;
    while (d && p[d - 1] != '/') d--;
    size_t n = f - d < sizeof t - 1 ? f - d : sizeof t - 1;
    memcpy(t, p + d, n); t[n] = 0;
    return t;
}
static int oui(void)
{
    char c, premier = 0; int vu = 0;
    while (read(0, &c, 1) == 1 && c != '\n') if (!vu++) premier = c;
    return premier == 'y' || premier == 'Y';
}
static int demande(const char *verbe, const char *p) { dprintf(2, "%s %s ? ", verbe, p); return oui(); }
/* noms d'un dossier, sans . ni .. ; -1 si illisible */
static int contenu(const char *p, char ***v, int caches)
{
    DIR *d = opendir(p);
    if (!d) return -1;
    struct dirent *e; int n = 0, cap = 0; *v = NULL;
    while ((e = readdir(d))) {
        int point = !strcmp(e->d_name, ".") || !strcmp(e->d_name, "..");
        if (caches < 2 && point) continue;
        if (!caches && e->d_name[0] == '.') continue;
        if (n == cap) { cap = cap * 2 + 32; *v = realloc(*v, cap * sizeof **v); if (!*v) exit(2); }
        (*v)[n++] = strdup(e->d_name);
    }
    closedir(d);
    return n;
}
static void libere_noms(char **v, int n) { while (n > 0) free(v[--n]); free(v); }

/* ---------- ls ---------- */
static struct { int caches, lng, num, groupe, proprio, rec, dossier, marque, barre, inverse, taille, temps, inode, brut, change, acces, suivre; } L;   /* suivre : 1 = -H, 2 = -L */
struct entree { char *nom; struct stat s; char *chemin; };
static time_t date_de(const struct stat *s) { return L.change ? s->st_ctime : L.acces ? s->st_atime : s->st_mtime; }
static int ordre(const void *a, const void *b)
{
    const struct entree *x = a, *y = b; int r = 0;
    if (L.taille) r = x->s.st_size < y->s.st_size ? 1 : x->s.st_size > y->s.st_size ? -1 : 0;
    else if (L.temps) r = date_de(&x->s) < date_de(&y->s) ? 1 : date_de(&x->s) > date_de(&y->s) ? -1 : 0;
    if (!r) r = strcmp(x->nom, y->nom);
    return L.inverse ? -r : r;
}
static void une_ligne(const struct entree *e)
{
    const struct stat *s = &e->s;
    if (L.inode) printf("%lu ", (unsigned long)s->st_ino);
    if (L.lng) {
        char dr[11], quand[32]; droits(s->st_mode, dr);
        if (s->st_mode & S_ISGID) dr[6] = 's';
        printf("%s %2u ", dr, s->st_nlink);
        if (L.proprio) {
            struct passwd *u = L.num ? NULL : getpwuid(s->st_uid);
            if (u) printf("%-8s ", u->pw_name); else printf("%-8u ", s->st_uid);
        }
        if (L.groupe) {
            struct group *g = L.num ? NULL : getgrgid(s->st_gid);
            if (g) printf("%-8s ", g->gr_name); else printf("%-8u ", s->st_gid);
        }
        time_t t = date_de(s), ici = time(0);
        strftime(quand, sizeof quand, t > ici - 182 * 86400 && t <= ici + 60 ? "%b %e %H:%M" : "%b %e  %Y", localtime(&t));
        printf("%7ld %s ", (long)s->st_size, quand);
    }
    fputs(e->nom, stdout);
    if (S_ISDIR(s->st_mode) && (L.marque || L.barre)) putchar('/');
    else if (L.marque && !L.lng && S_ISLNK(s->st_mode)) putchar('@');
    else if (L.marque && S_ISFIFO(s->st_mode)) putchar('|');
    else if (L.marque && S_ISREG(s->st_mode) && (s->st_mode & 0111)) putchar('*');
    if (L.lng && S_ISLNK(s->st_mode)) {
        char but[PATH_MAX]; ssize_t n = readlink(e->chemin, but, sizeof but - 1);
        if (n >= 0) { but[n] = 0; printf(" -> %s", but); }
    }
    putchar('\n');
}
static void ls_dossier(const char *p, int titre, int profondeur)
{
    static int deja;
    char **v; int n = contenu(p, &v, L.caches);
    if (n < 0) { echec(p); return; }
    struct entree *t = malloc((n + 1) * sizeof *t); int m = 0; long blocs = 0;
    if (!t) exit(2);
    for (int i = 0; i < n; i++) {
        char *c = joint(p, v[i]);
        /* -L : la cible, et le lien lui-meme s'il ne mene nulle part */
        if ((L.suivre == 2 && !stat(c, &t[m].s)) || !lstat(c, &t[m].s)) { t[m].nom = v[i]; t[m].chemin = c; blocs += (t[m].s.st_size + 511) / 512; m++; }
        else { echec(c); free(c); }
    }
    if (!L.brut) qsort(t, m, sizeof *t, ordre);
    if (titre) printf("%s%s:\n", deja ? "\n" : "", p);
    deja = 1;
    if (L.lng) printf("total %ld\n", blocs);
    for (int i = 0; i < m; i++) une_ligne(&t[i]);
    if (L.rec && profondeur < 32)
        for (int i = 0; i < m; i++) {
            if (!S_ISDIR(t[i].s.st_mode) || !strcmp(t[i].nom, ".") || !strcmp(t[i].nom, "..")) continue;
            char *c = joint(p, t[i].nom); ls_dossier(c, 1, profondeur + 1); free(c);
        }
    for (int i = 0; i < m; i++) free(t[i].chemin);
    free(t); libere_noms(v, n);
}
static int fait_ls(int ac, char **av)
{
    int i = 1;
    L.proprio = L.groupe = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) switch (*o) {
        case 'a': L.caches = 2; break;
        case 'A': if (!L.caches) L.caches = 1; break;
        case 'l': L.lng = 1; break;
        case 'n': L.lng = L.num = 1; break;
        case 'g': L.lng = 1; L.proprio = 0; break;
        case 'o': L.lng = 1; L.groupe = 0; break;
        case 'R': L.rec = 1; break;
        case 'd': L.dossier = 1; break;
        case 'F': L.marque = 1; break;
        case 'p': L.barre = 1; break;
        case 'r': L.inverse = 1; break;
        case 'S': L.taille = 1; L.temps = 0; break;
        case 't': L.temps = 1; L.taille = 0; break;
        case 'i': L.inode = 1; break;
        case 'f': L.brut = 1; L.caches = 2; break;
        case 'c': L.change = 1; L.acces = 0; break;
        case 'u': L.acces = 1; L.change = 0; break;
        case '1': break;
        case 'H': L.suivre = 1; break;
        case 'L': L.suivre = 2; break;
        default: dprintf(2, "ls: -%c non pris en charge\n", *o); return 2;
        }
    }
    int n = ac - i ? ac - i : 1, f = 0, d = 0;
    struct entree *fic = malloc(n * sizeof *fic), *dos = malloc(n * sizeof *dos);
    if (!fic || !dos) return 2;
    for (int k = 0; k < n; k++) {
        struct entree e = { i < ac ? av[i + k] : "." };
        /* un lien donne en operande est suivi, sauf avec -l, -d ou -F (hors -H et -L) */
        int suit = L.suivre || (!L.lng && !L.dossier && !L.marque);
        e.chemin = e.nom;
        if (!(suit && !stat(e.nom, &e.s)) && lstat(e.nom, &e.s)) { echec(e.nom); continue; }
        if (S_ISDIR(e.s.st_mode) && !L.dossier) dos[d++] = e; else fic[f++] = e;
    }
    qsort(fic, f, sizeof *fic, ordre); qsort(dos, d, sizeof *dos, ordre);
    for (int k = 0; k < f; k++) une_ligne(&fic[k]);
    for (int k = 0; k < d; k++) { if (f && !k) putchar('\n'); ls_dossier(dos[k].nom, n > 1 || L.rec, 0); }
    return erreur;
}

/* ---------- rm ---------- */
static int rm_f, rm_i, rm_r;
static void efface(const char *p, int profondeur)
{
    struct stat s;
    if (lstat(p, &s)) { if (!(rm_f && errno == ENOENT)) echec(p); return; }
    int dossier = S_ISDIR(s.st_mode);
    if (dossier && !rm_r) { dprintf(2, "rm: %s est un dossier\n", p); erreur = 1; return; }
    int protege = !rm_f && isatty(0) && !S_ISLNK(s.st_mode) && access(p, W_OK);
    if (dossier) {
        char **v; int n = contenu(p, &v, 2);
        if (n < 0) { echec(p); return; }
        int utiles = 0;
        for (int k = 0; k < n; k++) utiles += strcmp(v[k], ".") && strcmp(v[k], "..");
        if (utiles && (rm_i || protege) && !demande("rm: parcourir", p)) { libere_noms(v, n); return; }
        for (int k = 0; k < n && profondeur < 64; k++) {
            if (!strcmp(v[k], ".") || !strcmp(v[k], "..")) continue;
            char *c = joint(p, v[k]); efface(c, profondeur + 1); free(c);
        }
        libere_noms(v, n);
    }
    if ((rm_i || protege) && !demande("rm: supprimer", p)) return;
    if (dossier ? rmdir(p) : unlink(p)) echec(p);
}
static int fait_rm(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'f') rm_f = 1, rm_i = 0; else if (*o == 'i') rm_i = 1, rm_f = 0;
            else if (*o == 'r' || *o == 'R') rm_r = 1;
            else { dprintf(2, "rm: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (i == ac && !rm_f) { dprintf(2, "usage: rm [-fiRr] fichier...\n"); return 2; }
    struct stat racine; stat("/", &racine);
    for (; i < ac; i++) {
        const char *b = dernier(av[i]); struct stat s;
        if (!strcmp(b, ".") || !strcmp(b, "..") || (!lstat(av[i], &s) && s.st_dev == racine.st_dev && s.st_ino == racine.st_ino)) {
            dprintf(2, "rm: refus de supprimer %s\n", av[i]); erreur = 1; continue;
        }
        efface(av[i], 0);
    }
    return erreur;
}

/* ---------- cp et mv ---------- */
static int cp_i, cp_p, cp_r, cp_f, cp_suivre;   /* 0 : defaut, 'H', 'L', 'P' */
static struct stat cp_racine;       /* dossier cree en premier : ne pas le recopier dans lui-meme */
static int cp_vu;
static void attributs(const char *vers, const struct stat *s)
{
    struct utimbuf t = { s->st_atime, s->st_mtime };
    if (utime(vers, &t)) echec(vers);
    mode_t m = s->st_mode & 07777;
    if (chown(vers, s->st_uid, s->st_gid)) m &= ~(S_ISUID | S_ISGID);   /* sans droit : pas d'erreur */
    if (chmod(vers, m)) echec(vers);
}
static void copie(const char *de, const char *vers, int profondeur)
{
    struct stat s, d;
    int suit = cp_suivre == 'L' || (cp_suivre == 'H' && !profondeur) || (!cp_suivre && !cp_r);
    if (suit ? stat(de, &s) : lstat(de, &s)) { echec(de); return; }
    int existe = !stat(vers, &d);
    if (S_ISLNK(s.st_mode)) {
        char but[PATH_MAX]; ssize_t n = readlink(de, but, sizeof but - 1);
        if (n < 0) { echec(de); return; }
        but[n] = 0;
        if (!lstat(vers, &d)) {
            if (s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "cp: %s et %s : meme fichier\n", de, vers); erreur = 1; return; }
            if (cp_i && !demande("cp: ecraser", vers)) return;
            if (unlink(vers)) { echec(vers); return; }
        }
        if (symlink(but, vers)) echec(vers); else if (cp_p) lchown(vers, s.st_uid, s.st_gid);
        return;
    }
    if (existe && s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "cp: %s et %s : meme fichier\n", de, vers); erreur = 1; return; }
    if (S_ISDIR(s.st_mode)) {
        if (!cp_r) { dprintf(2, "cp: %s est un dossier (-R absent)\n", de); erreur = 1; return; }
        if (cp_vu && s.st_dev == cp_racine.st_dev && s.st_ino == cp_racine.st_ino) { dprintf(2, "cp: %s : copie d'un dossier dans lui-meme\n", de); erreur = 1; return; }
        if (existe && !S_ISDIR(d.st_mode)) { dprintf(2, "cp: %s n'est pas un dossier\n", vers); erreur = 1; return; }
        if (!existe && mkdir(vers, (s.st_mode & 0777) | 0700)) { echec(vers); return; }
        if (!cp_vu && !stat(vers, &cp_racine)) cp_vu = 1;
        char **v; int n = contenu(de, &v, 2);
        if (n < 0) { echec(de); return; }
        for (int k = 0; k < n && profondeur < 64; k++) {
            if (!strcmp(v[k], ".") || !strcmp(v[k], "..")) continue;
            char *a = joint(de, v[k]), *b = joint(vers, v[k]); copie(a, b, profondeur + 1); free(a); free(b);
        }
        libere_noms(v, n);
        if (cp_p) attributs(vers, &s);
        else if (!existe) { mode_t u = umask(0); umask(u); chmod(vers, s.st_mode & 0777 & ~u); }
        return;
    }
    if (existe && S_ISDIR(d.st_mode)) { dprintf(2, "cp: %s est un dossier\n", vers); erreur = 1; return; }
    if (existe && cp_i && !demande("cp: ecraser", vers)) return;
    if (cp_r && S_ISFIFO(s.st_mode)) {
        if (existe && unlink(vers)) { echec(vers); return; }
        if (mkfifo(vers, s.st_mode & 0777)) echec(vers); else if (cp_p) attributs(vers, &s);
        return;
    }
    if (cp_r && !S_ISREG(s.st_mode)) { dprintf(2, "cp: %s : fichier special non copie\n", de); erreur = 1; return; }
    int e = open(de, O_RDONLY);
    if (e < 0) { echec(de); return; }
    int f = open(vers, existe ? O_WRONLY | O_TRUNC : O_WRONLY | O_CREAT, s.st_mode & 0777);
    if (f < 0 && existe && cp_f && !unlink(vers)) f = open(vers, O_WRONLY | O_CREAT, s.st_mode & 0777);
    if (f < 0) { echec(vers); close(e); return; }
    copie_flux(e, f); close(e); close(f);
    if (cp_p) attributs(vers, &s);
}
/* destination finale : dans le dossier cible, ou la cible elle-meme */
static void vers_cible(int ac, char **av, int i, const char *qui, void (*agit)(const char *, const char *))
{
    struct stat c; const char *cible = av[ac - 1];
    int dossier = !stat(cible, &c) && S_ISDIR(c.st_mode);
    if (ac - i > 2 && !dossier) { dprintf(2, "%s: %s n'est pas un dossier\n", qui, cible); erreur = 1; return; }
    for (; i < ac - 1; i++) {
        char *v = dossier ? joint(cible, dernier(av[i])) : strdup(cible);
        agit(av[i], v); free(v);
    }
}
static void cp_un(const char *de, const char *vers) { cp_vu = 0; copie(de, vers, 0); }
static int fait_cp(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') cp_i = 1; else if (*o == 'f') cp_f = 1; else if (*o == 'p') cp_p = 1;
            else if (*o == 'r' || *o == 'R') cp_r = 1; else if (*o == 'H' || *o == 'L' || *o == 'P') cp_suivre = *o;
            else { dprintf(2, "cp: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (ac - i < 2) { dprintf(2, "usage: cp [-fiprR] source... cible\n"); return 2; }
    vers_cible(ac, av, i, "cp", cp_un);
    return erreur;
}
static int mv_i, mv_f;
static void deplace(const char *de, const char *vers)
{
    struct stat s, d;
    if (lstat(de, &s)) { echec(de); return; }
    if (!lstat(vers, &d)) {
        if (s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "mv: %s et %s : meme fichier\n", de, vers); erreur = 1; return; }
        if (!mv_f && (mv_i || (isatty(0) && !S_ISLNK(d.st_mode) && access(vers, W_OK))) && !demande("mv: remplacer", vers)) return;
        if (!S_ISDIR(s.st_mode) != !S_ISDIR(d.st_mode)) { dprintf(2, "mv: %s et %s : types differents\n", de, vers); erreur = 1; return; }
    }
    if (!rename(de, vers)) return;
    if (errno != EXDEV) { echec(vers); return; }
    /* d'un systeme de fichiers a l'autre (/disque) : copier puis supprimer la source */
    if (!lstat(vers, &d) && (S_ISDIR(d.st_mode) ? rmdir(vers) : unlink(vers))) { echec(vers); return; }
    int avant = erreur; erreur = 0; cp_vu = 0; cp_r = cp_p = 1; cp_suivre = 'P';
    copie(de, vers, 0);
    if (!erreur) { rm_r = rm_f = 1; efface(de, 0); }
    erreur |= avant;
}
static int fait_mv(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') mv_i = 1, mv_f = 0; else if (*o == 'f') mv_f = 1, mv_i = 0;
            else { dprintf(2, "mv: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (ac - i < 2) { dprintf(2, "usage: mv [-fi] source... cible\n"); return 2; }
    vers_cible(ac, av, i, "mv", deplace);
    return erreur;
}
