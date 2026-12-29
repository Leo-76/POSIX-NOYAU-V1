/* copie le composant suivant ; renvoie la suite, NULL s'il n'y en a plus */
static const char *composant(const char *p, char *nom, int *trop)
{
    while (*p == '/') p++;
    if (!*p) return NULL;
    int n = 0;
    while (*p && *p != '/') { if (n < NAME_MAX) nom[n++] = *p; else *trop = 1; p++; }
    nom[n] = 0;
    while (*p == '/') p++;
    return p;
}
/* mode : SUIT (le dernier lien symbolique aussi), PARENT, ou LIEN (le dernier lien n'est pas suivi).
   Les liens rencontres en chemin sont toujours suivis, sauf si la barre finale manque en mode LIEN. */
enum { SUIT, PARENT, LIEN };
/* la racine vue par le processus courant : les chemins absolus en partent et « .. » n'en sort pas */
static struct inode *ma_racine(void) { return cur && cur->prac ? cur->prac : racine; }
int fs_sous_racine(struct inode *d)
{
    struct inode *r = ma_racine();
    for (;;) {
        if (d == r) return 1;
        if (d == racine) return 0;
        if (racine_disque && d == racine_disque) d = racine;
        else if (dir_cherche(d, "..", &d)) return 0;
    }
}
static int resout(const char *p, int mode, struct inode **res, char *nom)
{
    static char tampons[2][PATH_MAX];       /* le noyau n'est pas preemptible */
    int lequel = 0, liens = 0;
    if (!*p) return -ENOENT;
    struct inode *limite = ma_racine();
    struct inode *ip = *p == '/' ? limite : cur ? cur->cwd : racine;
    if (cur && *p != '/') for (int k = 0; k < 2; k++) if (cur->at_chemin[k] == p && cur->at_base[k]) ip = cur->at_base[k];
    int trop = 0, barre = p[strlen(p) - 1] == '/'; const char *suite;
    while ((suite = composant(p, nom, &trop))) {
        if (trop) return -ENAMETOOLONG;
        if (!S_ISDIR(ip->mode)) return -ENOTDIR;
        if (cur && permission(ip, X_OK)) return -EACCES;
        if (mode == PARENT && !*suite) { *res = ip; return 0; }
        struct inode *dir = ip;
        if (ip == limite && !strcmp(nom, "..")) { }                         /* deja a la racine */
        else if (ip == racine_disque && ip && !strcmp(nom, "..")) ip = racine;   /* sortie du disque */
        else if (dir_cherche(ip, nom, &ip)) return -ENOENT;
        else if (ip == point_montage && racine_disque) ip = racine_disque;
        p = suite;
        if (S_ISLNK(ip->mode) && (*suite || barre || mode != LIEN)) {
            /* le chemin devient : contenu du lien, puis ce qui restait a parcourir */
            if (++liens > SYMLOOP_MAX) return -ELOOP;
            char *t = tampons[lequel ^= 1];
            u64 n = ip->size, r = strlen(suite);
            if (n + r + 2 > PATH_MAX) return -ENAMETOOLONG;
            char reste[PATH_MAX];
            memcpy(reste, suite, r + 1);
            inode_lit(ip, t, 0, n);
            if (r || barre) t[n++] = '/';
            memcpy(t + n, reste, r + 1);
            if (!*t) return -ENOENT;
            p = t; ip = *t == '/' ? limite : dir;
        }
    }
    if (mode == PARENT) return -EEXIST;          /* le chemin est la racine */
    if (barre && !S_ISDIR(ip->mode)) return -ENOTDIR;
    *res = ip;
    return 0;
}
