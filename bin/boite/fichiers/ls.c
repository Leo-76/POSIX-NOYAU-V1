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
static struct { int caches, lng, num, groupe, proprio, rec, dossier, marque, barre, inverse, taille, temps, inode, brut, change, acces, suivre, format, kilo, question, blocs; } L;   /* suivre : 1 = -H, 2 = -L */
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
static long taille_blocs(const struct stat *s) { long b = (s->st_size + 511) / 512; return L.kilo ? (b + 1) / 2 : b; }
static char marque_de(const struct stat *s)
{
    if (S_ISDIR(s->st_mode)) return L.marque || L.barre ? '/' : 0;
    if (!L.marque) return 0;
    if (S_ISLNK(s->st_mode)) return L.lng ? 0 : '@';
    if (S_ISFIFO(s->st_mode)) return '|';
    return S_ISREG(s->st_mode) && (s->st_mode & 0111) ? '*' : 0;
}
static void ecrit_nom(const char *n) { for (; *n; n++) putchar(L.question && !isprint((unsigned char)*n) ? '?' : *n); }
static void une_ligne(const struct entree *e)
{
    const struct stat *s = &e->s;
    if (L.inode) printf("%lu ", (unsigned long)s->st_ino);
    if (L.blocs) printf("%ld ", taille_blocs(s));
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
    ecrit_nom(e->nom);
    if (marque_de(s)) putchar(marque_de(s));
    if (L.lng && S_ISLNK(s->st_mode)) {
        char but[PATH_MAX]; ssize_t n = readlink(e->chemin, but, sizeof but - 1);
        if (n >= 0) { but[n] = 0; printf(" -> %s", but); }
    }
    putchar('\n');
}
/* -C (en colonnes), -x (en lignes), -m (separes par des virgules) */
static int largeur_de(const struct entree *e)
{
    char t[64]; int n = strlen(e->nom) + (marque_de(&e->s) != 0);
    if (L.inode) n += snprintf(t, sizeof t, "%lu ", (unsigned long)e->s.st_ino);
    if (L.blocs) n += snprintf(t, sizeof t, "%ld ", taille_blocs(&e->s));
    return n;
}
static void court(const struct entree *e)
{
    if (L.inode) printf("%lu ", (unsigned long)e->s.st_ino);
    if (L.blocs) printf("%ld ", taille_blocs(&e->s));
    ecrit_nom(e->nom);
    if (marque_de(&e->s)) putchar(marque_de(&e->s));
}
static void liste(const struct entree *t, int m)
{
    if (!L.format || L.lng) { for (int i = 0; i < m; i++) une_ligne(&t[i]); return; }
    const char *c = getenv("COLUMNS");
    int large = c && atoi(c) > 0 ? atoi(c) : 80, max = 0, col = 0;
    for (int i = 0; i < m; i++) if (largeur_de(&t[i]) > max) max = largeur_de(&t[i]);
    if (L.format == 'm') {
        for (int i = 0; i < m; i++) {
            int l = largeur_de(&t[i]);
            if (col && col + 2 + l >= large) { fputs(",\n", stdout); col = 0; }
            else if (col) { fputs(", ", stdout); col += 2; }
            court(&t[i]); col += l;
        }
        if (m) putchar('\n');
        return;
    }
    int par_ligne = large / (max + 2) > 0 ? large / (max + 2) : 1, lignes = (m + par_ligne - 1) / par_ligne;
    for (int y = 0; y < lignes; y++) {
        for (int x = 0; x < par_ligne; x++) {
            int i = L.format == 'x' ? y * par_ligne + x : x * lignes + y;
            if (i >= m) break;
            int suivant = L.format == 'x' ? i + 1 : i + lignes;
            court(&t[i]);
            if (x + 1 < par_ligne && suivant < m) for (int k = largeur_de(&t[i]); k < max + 2; k++) putchar(' ');
        }
        putchar('\n');
    }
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
    if (L.lng || L.blocs) printf("total %ld\n", L.kilo ? (blocs + 1) / 2 : blocs);
    liste(t, m);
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
        case '1': L.format = 0; break;
        case 'C': L.format = 'C'; L.lng = 0; break;
        case 'm': L.format = 'm'; L.lng = 0; break;
        case 'x': L.format = 'x'; L.lng = 0; break;
        case 'k': L.kilo = 1; break;
        case 'q': L.question = 1; break;
        case 's': L.blocs = 1; break;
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
    liste(fic, f);
    for (int k = 0; k < d; k++) { if (f && !k) putchar('\n'); ls_dossier(dos[k].nom, n > 1 || L.rec, 0); }
    return erreur;
}
