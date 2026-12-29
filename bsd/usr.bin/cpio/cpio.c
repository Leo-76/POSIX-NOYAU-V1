/* cpio : archives au format « odc » (070707, par defaut) ou « newc » (070701).
   cpio -o [-v] [-H odc|newc] < noms > archive      creer
   cpio -i [-tdmuv] [motif...] < archive            extraire ou (-t) lister
   cpio -p [-dmuv] dossier < noms                   copier une liste de fichiers
   A l'extraction les noms absolus perdent leur « / », et un nom qui contient « .. » ou traverse un
   lien symbolique est refuse. Les liens physiques sont stockes comme des fichiers distincts. */
#include "libc.h"

static int lister, creer_dossiers, garder_date, ecraser, bavard, neuf, statut;
static unsigned long ecrits;

static void mort(const char *m) { dprintf(2, "cpio: %s\n", m); exit(2); }
static void rate(const char *nom) { dprintf(2, "cpio: %s : %s\n", nom, strerror(errno)); statut = 1; }

static void sort_(const void *p, size_t n)
{
    const char *t = p;
    ecrits += n;
    while (n) {
        ssize_t k = write(1, t, n);
        if (k <= 0) mort("ecriture de l'archive impossible");
        t += k; n -= k;
    }
}
static unsigned long lus;
static void entre(void *p, size_t n)
{
    char *t = p;
    lus += n;
    while (n) {
        ssize_t k = read(0, t, n);
        if (k <= 0) mort("archive tronquee");
        t += k; n -= k;
    }
}
static void aligne_sortie(unsigned long pas) { static const char z[512]; if (ecrits % pas) sort_(z, pas - ecrits % pas); }
static void aligne_entree(unsigned long pas) { char z[4]; if (lus % pas) entre(z, pas - lus % pas); }

struct entete { unsigned long ino, mode, uid, gid, nlink, mtime, taille, rdev; char nom[PATH_MAX]; };

static void ecrit_entete(const struct entete *e)
{
    char t[128];
    size_t n = strlen(e->nom) + 1;
    if (neuf) {
        snprintf(t, sizeof t, "070701%08lX%08lX%08lX%08lX%08lX%08lX%08lX%08X%08X%08X%08lX%08lX%08X",
                 e->ino, e->mode, e->uid, e->gid, e->nlink, e->mtime, e->taille, 0, 0, 0, e->rdev, (unsigned long)n, 0);
    } else {
        if (e->taille > 077777777777UL || n > 0777777) mort("trop grand pour ce format");
        snprintf(t, sizeof t, "070707%06o%06lo%06lo%06lo%06lo%06lo%06lo%011lo%06lo%011lo",
                 0, e->ino & 0777777, e->mode & 0777777, e->uid & 0777777, e->gid & 0777777, e->nlink & 0777777,
                 e->rdev & 0777777, e->mtime, (unsigned long)n, e->taille);
    }
    sort_(t, strlen(t));
    sort_(e->nom, n);
    if (neuf) aligne_sortie(4);
}

static unsigned long champ(const char **p, int n, int base)
{
    unsigned long v = 0;
    while (n--) {
        int c = *(*p)++, d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
            : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99;
        if (d >= base) mort("entete incorrect");
        v = v * base + d;
    }
    return v;
}

static void lit_entete(struct entete *e)
{
    char t[120];
    const char *p = t + 6;
    unsigned long n;
    entre(t, 6);
    neuf = !memcmp(t, "070701", 6) || !memcmp(t, "070702", 6);
    if (neuf) {
        entre(t + 6, 104);
        e->ino = champ(&p, 8, 16); e->mode = champ(&p, 8, 16); e->uid = champ(&p, 8, 16); e->gid = champ(&p, 8, 16);
        e->nlink = champ(&p, 8, 16); e->mtime = champ(&p, 8, 16); e->taille = champ(&p, 8, 16);
        champ(&p, 8, 16); champ(&p, 8, 16); champ(&p, 8, 16);
        e->rdev = champ(&p, 8, 16); n = champ(&p, 8, 16);
    } else {
        if (memcmp(t, "070707", 6)) mort("ce n'est pas une archive cpio (odc ou newc)");
        entre(t + 6, 70);
        champ(&p, 6, 8); e->ino = champ(&p, 6, 8); e->mode = champ(&p, 6, 8); e->uid = champ(&p, 6, 8);
        e->gid = champ(&p, 6, 8); e->nlink = champ(&p, 6, 8); e->rdev = champ(&p, 6, 8);
        e->mtime = champ(&p, 11, 8); n = champ(&p, 6, 8); e->taille = champ(&p, 11, 8);
    }
    if (!n || n > sizeof e->nom) mort("nom trop long");
    entre(e->nom, n);
    if (e->nom[n - 1]) mort("entete incorrect");
    if (neuf) aligne_entree(4);
}

/* envoie le contenu d'un fichier, exactement taille octets */
static void contenu(int fd, unsigned long taille, int vers)
{
    char t[4096];
    while (taille) {
        ssize_t k = read(fd, t, taille < sizeof t ? taille : sizeof t);
        if (k <= 0) mort("fichier raccourci pendant la lecture");
        if (vers == 1) sort_(t, k);
        else if (write(vers, t, k) != k) mort("ecriture impossible");
        taille -= k;
    }
}

static int ligne(char *l, size_t n)
{
    while (fgets(l, n, stdin)) {
        l[strcspn(l, "\n")] = 0;
        if (*l) return 1;
    }
    return 0;
}

static void creer(void)
{
    static struct entete e;
    char l[PATH_MAX];
    while (ligne(l, sizeof l)) {
        struct stat s;
        if (lstat(l, &s)) { rate(l); continue; }
        e = (struct entete){ s.st_ino, s.st_mode, s.st_uid, s.st_gid, s.st_nlink, s.st_mtime, 0, s.st_rdev, "" };
        strlcpy(e.nom, l, sizeof e.nom);
        int fd = -1;
        char lien[PATH_MAX];
        if (S_ISREG(s.st_mode)) {
            if ((fd = open(l, O_RDONLY)) < 0) { rate(l); continue; }
            e.taille = s.st_size;
        } else if (S_ISLNK(s.st_mode)) {
            ssize_t k = readlink(l, lien, sizeof lien);
            if (k < 0) { rate(l); continue; }
            e.taille = k;
        }
        if (neuf) e.nlink = S_ISDIR(s.st_mode) ? s.st_nlink : 1;
        ecrit_entete(&e);
        if (fd >= 0) { contenu(fd, e.taille, 1); close(fd); }
        else if (S_ISLNK(s.st_mode)) sort_(lien, e.taille);
        if (neuf) aligne_sortie(4);
        if (bavard) dprintf(2, "%s\n", l);
    }
    e = (struct entete){ .nlink = 1 };
    strcpy(e.nom, "TRAILER!!!");
    ecrit_entete(&e);
    aligne_sortie(512);
}

/* le nom sans « / » ni « ./ » de tete ; NULL s'il sort du dossier courant */
static char *sur(char *nom)
{
    while (*nom == '/' || (nom[0] == '.' && nom[1] == '/')) nom += *nom == '/' ? 1 : 2;
    for (char *p = nom; *p; ) {
        char *f = strchr(p, '/');
        size_t n = f ? (size_t)(f - p) : strlen(p);
        if (n == 2 && !memcmp(p, "..", 2)) return NULL;
        p += n + (f != NULL);
    }
    return nom;
}

/* les dossiers qui menent au nom : aucun lien symbolique ; crees avec -d */
static int chemin_sur(char *nom, size_t depuis)
{
    for (char *p = nom + depuis; (p = strchr(p, '/')); p++) {
        if (p == nom) continue;
        *p = 0;
        struct stat s;
        int r = lstat(nom, &s);
        if (r && errno == ENOENT && creer_dossiers) r = mkdir(nom, 0755) || lstat(nom, &s);
        int bon = !r && S_ISDIR(s.st_mode);
        if (!r && !bon) errno = ENOTDIR;
        *p = '/';
        if (!bon) return 0;
    }
    return 1;
}

/* cree le fichier nom ; son contenu vient de fd (taille octets) ; rend 0 s'il est pose */
static int pose(const char *nom, const struct entete *e, int fd, const char *lien)
{
    struct stat s;
    int la = !lstat(nom, &s), type = e->mode & S_IFMT;
    if (la && type == S_IFDIR && S_ISDIR(s.st_mode)) return 0;
    if (la && !ecraser && (unsigned long)s.st_mtime >= e->mtime) {
        dprintf(2, "cpio: %s : deja la et aussi recent (-u pour remplacer)\n", nom);
        return -1;
    }
    if (la && (S_ISDIR(s.st_mode) ? rmdir(nom) : unlink(nom))) { rate(nom); return -1; }
    if (type == S_IFDIR) { if (mkdir(nom, 0700)) { rate(nom); return -1; } }
    else if (type == S_IFLNK) { if (symlink(lien, nom)) { rate(nom); return -1; } }
    else if (type == S_IFIFO) { if (mkfifo(nom, e->mode & 07777)) { rate(nom); return -1; } }
    else if (type == S_IFREG) {
        int d = open(nom, O_WRONLY | O_CREAT | O_EXCL, 0600);
        if (d < 0) { rate(nom); return -1; }
        contenu(fd, e->taille, d);
        close(d);
    } else { dprintf(2, "cpio: %s : type de fichier non restaure\n", nom); statut = 1; return -1; }
    if (!geteuid()) lchown(nom, e->uid, e->gid);
    if (type != S_IFLNK) {
        chmod(nom, e->mode & 07777);
        if (garder_date) utime(nom, &(struct utimbuf){ e->mtime, e->mtime });
    }
    return 0;
}

static void saute(unsigned long n)
{
    char t[512];
    while (n) { size_t k = n < sizeof t ? n : sizeof t; entre(t, k); n -= k; }
}

static void extraire(int n, char **motifs)
{
    static struct entete e;
    for (;;) {
        lit_entete(&e);
        if (!strcmp(e.nom, "TRAILER!!!")) break;
        int pris = !n;
        for (int i = 0; i < n; i++) pris |= !fnmatch(motifs[i], e.nom, 0);
        if (e.taille > 1UL << 31) mort("fichier trop grand");
        unsigned long avant = lus;
        if (pris && lister) {
            if (bavard) printf("%06lo %4lu %4lu %8lu %s\n", e.mode, e.uid, e.gid, e.taille, e.nom);
            else puts(e.nom);
        } else if (pris) {
            char *nom = sur(e.nom);
            if (!nom) { dprintf(2, "cpio: %s : nom refuse (..)\n", e.nom); statut = 1; }
            else if (!*nom || !strcmp(nom, ".")) { }
            else if (!chemin_sur(nom, 0)) rate(nom);
            else {
                char lien[PATH_MAX];
                int ok = 1;
                if ((e.mode & S_IFMT) == S_IFLNK) {
                    if (e.taille >= sizeof lien) mort("lien trop long");
                    entre(lien, e.taille);
                    lien[e.taille] = 0;
                }
                ok = !pose(nom, &e, 0, lien);
                if ((e.mode & S_IFMT) == S_IFREG && ok) lus += e.taille;
                if (ok && bavard) dprintf(2, "%s\n", nom);
            }
        }
        saute(e.taille - (lus - avant));
        if (neuf) aligne_entree(4);
    }
    char t[512];
    while (read(0, t, sizeof t) > 0) { }           /* le bourrage, pour ne pas couper le tube */
}

static void copier(const char *dossier)
{
    char l[PATH_MAX];
    size_t base = strlen(dossier);
    while (ligne(l, sizeof l)) {
        static struct entete e;
        struct stat s;
        if (lstat(l, &s)) { rate(l); continue; }
        char *nom = sur(l);
        if (!nom) { dprintf(2, "cpio: %s : nom refuse (..)\n", l); statut = 1; continue; }
        if (!*nom || !strcmp(nom, ".")) continue;
        char but[PATH_MAX];
        if (snprintf(but, sizeof but, "%s/%s", dossier, nom) >= (int)sizeof but) { statut = 1; continue; }
        e = (struct entete){ s.st_ino, s.st_mode, s.st_uid, s.st_gid, 1, s.st_mtime, S_ISREG(s.st_mode) ? s.st_size : 0, s.st_rdev, "" };
        char lien[PATH_MAX] = "";
        int fd = -1;
        if (S_ISREG(s.st_mode) && (fd = open(l, O_RDONLY)) < 0) { rate(l); continue; }
        if (S_ISLNK(s.st_mode)) {
            ssize_t k = readlink(l, lien, sizeof lien - 1);
            if (k < 0) { rate(l); continue; }
            lien[k] = 0;
        }
        if (!chemin_sur(but, base + 1)) rate(but);
        else if (!pose(but, &e, fd, lien) && bavard) dprintf(2, "%s\n", but);
        if (fd >= 0) close(fd);
    }
}

int main(int ac, char **av)
{
    int mode = 0, c;
    while ((c = getopt(ac, av, "oiptdmuvH:")) != -1) {
        if (c == 'o' || c == 'i' || c == 'p') { if (mode) goto usage; mode = c; }
        else if (c == 't') lister = 1;
        else if (c == 'd') creer_dossiers = 1;
        else if (c == 'm') garder_date = 1;
        else if (c == 'u') ecraser = 1;
        else if (c == 'v') bavard = 1;
        else if (c == 'H' && !strcmp(optarg, "newc")) neuf = 1;
        else if (c == 'H' && !strcmp(optarg, "odc")) neuf = 0;
        else goto usage;
    }
    if (mode == 'o' && optind == ac) creer();
    else if (mode == 'i') extraire(ac - optind, av + optind);
    else if (mode == 'p' && ac - optind == 1) {
        struct stat s;
        if (stat(av[optind], &s) || !S_ISDIR(s.st_mode)) { dprintf(2, "cpio: %s : pas un dossier\n", av[optind]); return 2; }
        copier(av[optind]);
    } else goto usage;
    fflush(stdout);
    return statut;
usage:
    dprintf(2, "usage: cpio -o [-v] [-H odc|newc] | -i [-tdmuv] [motif...] | -p [-dmuv] dossier\n");
    return 2;
}
