/* pax : archives au format ustar (lister, extraire, creer, copier). Ni liens symboliques ni format cpio. */
#include <tar.h>

struct entete {
    char nom[100], mode[8], uid[8], gid[8], taille[12], date[12], somme[8], genre, lien[100],
         magie[6], version[2], prop[32], groupe[32], majeur[8], mineur[8], prefixe[155], fin[12];
};
struct pax {
    int verbeux, sans_ecraser, seul, suivre, operande, fd;        /* -v, -k, -d, archive */
    ino_t archive;
    char **motifs; int nm, *trouves;
    struct { ino_t ino; char *nom; } *liens; int nl, capl;  /* fichiers a plusieurs liens deja ecrits */
    long octets;
};
static void pax_octal(char *d, int n, unsigned long v)
{
    d[n - 1] = 0;
    for (int i = n - 2; i >= 0; i--) d[i] = '0' + (v & 7), v >>= 3;
}
static unsigned long pax_valeur(const char *s, int n)
{
    unsigned long v = 0;
    while (n && *s == ' ') s++, n--;
    for (; n && *s >= '0' && *s <= '7'; s++, n--) v = v * 8 + *s - '0';
    return v;
}
static unsigned pax_somme(const struct entete *h)
{
    const unsigned char *p = (const unsigned char *)h; unsigned s = 0;
    for (int i = 0; i < 512; i++) s += i >= 148 && i < 156 ? ' ' : p[i];
    return s;
}
static int pax_met(struct pax *x, const void *b, size_t n)
{
    if (write(x->fd, b, n) != (ssize_t)n) { echec("pax: ecriture"); return -1; }
    x->octets += n;
    return 0;
}
static ssize_t pax_prend(struct pax *x, void *b, size_t n)
{
    size_t k = 0;
    while (k < n) {
        ssize_t r = read(x->fd, (char *)b + k, n - k);
        if (r <= 0) break;
        k += r;
    }
    return k;
}
/* un nom de plus de 100 caracteres est coupe en prefixe et nom */
static int pax_nomme(struct entete *h, const char *nom)
{
    size_t n = strlen(nom);
    if (n <= 100) { memcpy(h->nom, nom, n); return 0; }
    for (const char *c = nom + n - 101; *c; c++)
        if (*c == '/' && c > nom && c - nom <= 155 && c[1]) {
            memcpy(h->prefixe, nom, c - nom); memcpy(h->nom, c + 1, strlen(c + 1));
            return 0;
        }
    return -1;
}
static void pax_ajoute(struct pax *x, const char *chemin)
{
    struct stat s; struct entete h;
    if (((x->suivre == 'L' || (x->suivre == 'H' && x->operande)) && !stat(chemin, &s)) ? 0 : lstat(chemin, &s)) { echec(chemin); return; }
    x->operande = 0;
    if (x->archive && s.st_ino == x->archive) return;           /* l'archive elle-meme */
    char nom[PATH_MAX + 2];
    snprintf(nom, sizeof nom, "%s%s", chemin, S_ISDIR(s.st_mode) && chemin[strlen(chemin) - 1] != '/' ? "/" : "");
    memset(&h, 0, sizeof h);
    if (pax_nomme(&h, nom)) { dprintf(2, "pax: nom trop long : %s\n", chemin); erreur = 1; return; }
    h.genre = S_ISDIR(s.st_mode) ? DIRTYPE : S_ISFIFO(s.st_mode) ? FIFOTYPE : S_ISLNK(s.st_mode) ? SYMTYPE : REGTYPE;
    if (!S_ISDIR(s.st_mode) && !S_ISFIFO(s.st_mode) && !S_ISREG(s.st_mode) && !S_ISLNK(s.st_mode)) { dprintf(2, "pax: type non archive : %s\n", chemin); return; }
    if (S_ISLNK(s.st_mode)) {
        char but[PATH_MAX]; ssize_t n = readlink(chemin, but, sizeof but);
        if (n < 0 || n > 100) { dprintf(2, "pax: lien trop long : %s\n", chemin); erreur = 1; return; }
        memcpy(h.lien, but, n);
    }
    if (S_ISREG(s.st_mode) && s.st_nlink > 1) {
        for (int i = 0; i < x->nl; i++) if (x->liens[i].ino == s.st_ino && strlen(x->liens[i].nom) < 100) {
            h.genre = LNKTYPE; strcpy(h.lien, x->liens[i].nom);
        }
        if (h.genre != LNKTYPE) {
            if (x->nl == x->capl) x->liens = realloc(x->liens, (x->capl = x->capl * 2 + 16) * sizeof *x->liens);
            x->liens[x->nl].ino = s.st_ino; x->liens[x->nl++].nom = strdup(chemin);
        }
    }
    int f = -1;
    if (h.genre == REGTYPE && (f = open(chemin, O_RDONLY)) < 0) { echec(chemin); return; }
    off_t taille = h.genre == REGTYPE ? s.st_size : 0;
    pax_octal(h.mode, 8, s.st_mode & 07777); pax_octal(h.uid, 8, s.st_uid); pax_octal(h.gid, 8, s.st_gid);
    pax_octal(h.taille, 12, taille); pax_octal(h.date, 12, s.st_mtime);
    memcpy(h.magie, TMAGIC, TMAGLEN); memcpy(h.version, TVERSION, TVERSLEN);
    struct passwd *p = getpwuid(s.st_uid); if (p) strncpy(h.prop, p->pw_name, 31);
    struct group *g = getgrgid(s.st_gid); if (g) strncpy(h.groupe, g->gr_name, 31);
    pax_octal(h.somme, 7, pax_somme(&h)); h.somme[7] = ' ';
    if (x->verbeux) dprintf(2, "%s\n", chemin);
    if (!pax_met(x, &h, 512)) {
        for (off_t reste = taille; reste > 0; reste -= 512) {
            char b[512]; memset(b, 0, sizeof b);
            if (read(f, b, reste < 512 ? reste : 512) < 0) echec(chemin);
            if (pax_met(x, b, 512)) break;
        }
    }
    if (f >= 0) close(f);
    if (h.genre != DIRTYPE || x->seul) return;
    DIR *d = opendir(chemin);
    if (!d) { echec(chemin); return; }
    char **noms = NULL; int n = 0, cap = 0;
    for (struct dirent *e; (e = readdir(d));) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if (n == cap) noms = realloc(noms, (cap = cap * 2 + 16) * sizeof *noms);
        noms[n++] = strdup(e->d_name);
    }
    closedir(d);
    for (int i = 0; i < n; i++) {
        char c[PATH_MAX];
        if ((size_t)snprintf(c, sizeof c, "%s%s%s", chemin, chemin[strlen(chemin) - 1] == '/' ? "" : "/", noms[i]) < sizeof c) pax_ajoute(x, c);
        else { dprintf(2, "pax: chemin trop long sous %s\n", chemin); erreur = 1; }
        free(noms[i]);
    }
    free(noms);
}
static int pax_choisi(struct pax *x, const char *nom)
{
    if (!x->nm) return 1;
    for (int i = 0; i < x->nm; i++) {
        /* un motif qui designe un repertoire choisit aussi son contenu */
        char t[PATH_MAX]; size_t n = strlen(nom);
        if (n >= sizeof t) return 0;
        memcpy(t, nom, n + 1);
        for (;;) {
            if (!fnmatch(x->motifs[i], t, FNM_PATHNAME | FNM_PERIOD)) { x->trouves[i] = 1; return 1; }
            char *b = strrchr(t, '/');
            if (x->seul || !b) break;
            *b = 0;
        }
    }
    return 0;
}
/* refuse les noms qui sortiraient du repertoire courant */
static int pax_sur(const char *nom)
{
    if (*nom == '/' || !*nom) return 0;
    for (const char *p = nom; p; p = strchr(p, '/'), p = p ? p + 1 : NULL)
        if (p[0] == '.' && p[1] == '.' && (p[2] == '/' || !p[2])) return 0;
    return 1;
}
/* un repertoire intermediaire qui est un lien symbolique permettrait a une archive d'ecrire ailleurs */
static int pax_traverse(const char *nom)
{
    char t[260]; struct stat s;
    snprintf(t, sizeof t, "%s", nom);
    for (char *p = t + 1; *p; p++)
        if (*p == '/') { *p = 0; if (!lstat(t, &s) && S_ISLNK(s.st_mode)) return 1; *p = '/'; }
    return 0;
}
static void pax_parents(char *nom)
{
    for (char *p = nom + 1; *p; p++)
        if (*p == '/' && p[1]) { *p = 0; mkdir(nom, 0777); *p = '/'; }
}
static int pax_parcourt(struct pax *x, int extraire)
{
    struct entete h; int vus = 0;
    for (;;) {
        ssize_t r = pax_prend(x, &h, 512);
        if (r != 512) { if (!vus || r) { dprintf(2, "pax: archive tronquee ou vide\n"); return 1; } break; }
        if (!h.nom[0]) break;
        if (memcmp(h.magie, TMAGIC, 5) || pax_valeur(h.somme, 8) != pax_somme(&h)) { dprintf(2, "pax: ce n'est pas une archive ustar\n"); return 1; }
        vus++;
        char nom[260], lien[101];
        if (h.prefixe[0]) snprintf(nom, sizeof nom, "%.155s/%.100s", h.prefixe, h.nom); else snprintf(nom, sizeof nom, "%.100s", h.nom);
        snprintf(lien, sizeof lien, "%.100s", h.lien);
        size_t n = strlen(nom);
        while (n > 1 && nom[n - 1] == '/') nom[--n] = 0;
        unsigned long taille = pax_valeur(h.taille, 12), mode = pax_valeur(h.mode, 8);
        unsigned long blocs = h.genre == LNKTYPE || h.genre == SYMTYPE || h.genre == DIRTYPE || h.genre == FIFOTYPE ? 0 : (taille + 511) / 512;
        int choisi = pax_choisi(x, nom), f = -1;
        if (choisi && !extraire) {
            if (x->verbeux) {
                char d[32], m[11]; time_t t = pax_valeur(h.date, 12);
                strftime(d, sizeof d, "%b %e %H:%M", localtime(&t));
                droits((h.genre == DIRTYPE ? S_IFDIR : h.genre == FIFOTYPE ? S_IFIFO : h.genre == SYMTYPE ? S_IFLNK : S_IFREG) | mode, m);
                printf("%s %lu %lu %lu %s %s%s%s\n", m, pax_valeur(h.uid, 8), pax_valeur(h.gid, 8), taille, d, nom, h.genre == LNKTYPE ? " == " : h.genre == SYMTYPE ? " -> " : "", lien);
            } else puts(nom);
        } else if (choisi) {
            struct stat s; int existe = !lstat(nom, &s);
            if (!pax_sur(nom) || pax_traverse(nom) || (h.genre == LNKTYPE && (!pax_sur(lien) || pax_traverse(lien)))) { dprintf(2, "pax: nom refuse : %s\n", nom); erreur = 1; }
            else if (!(existe && x->sans_ecraser)) {
                if (x->verbeux) dprintf(2, "%s\n", nom);
                pax_parents(nom);
                if (h.genre == DIRTYPE) { if (mkdir(nom, mode) && errno != EEXIST) echec(nom); }
                else {
                    if (existe) unlink(nom);
                    if (h.genre == LNKTYPE) { if (link(lien, nom)) echec(nom); }
                    else if (h.genre == SYMTYPE) { if (symlink(lien, nom)) echec(nom); }
                    else if (h.genre == FIFOTYPE) { if (mkfifo(nom, mode)) echec(nom); }
                    else if (h.genre == REGTYPE || h.genre == AREGTYPE || h.genre == CONTTYPE) {
                        if ((f = open(nom, O_WRONLY | O_CREAT | O_TRUNC, mode & 0777)) < 0) echec(nom);
                    } else { dprintf(2, "pax: type non pris en charge : %s\n", nom); erreur = 1; }
                }
            }
        }
        for (unsigned long i = 0; i < blocs; i++) {
            char b[512];
            if (pax_prend(x, b, 512) != 512) { dprintf(2, "pax: archive tronquee\n"); return 1; }
            unsigned long k = taille - i * 512; if (k > 512) k = 512;
            if (f >= 0 && write(f, b, k) != (ssize_t)k) { echec(nom); close(f); f = -1; }
        }
        if (f >= 0) {
            close(f);
            struct utimbuf u = { pax_valeur(h.date, 12), pax_valeur(h.date, 12) };
            utime(nom, &u);
        }
    }
    for (int i = 0; i < x->nm; i++) if (!x->trouves[i]) { dprintf(2, "pax: absent de l'archive : %s\n", x->motifs[i]); erreur = 1; }
    return erreur;
}
static int fait_pax(int ac, char **av)
{
    static struct pax x; int i = 1, lire = 0, ecrire = 0; const char *archive = NULL;
    static const char *u = "pax [-r|-w] [-dkvHL] [-f archive] [-x ustar] [motif|fichier...] ; pax -rw [-dkv] fichier... repertoire";
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'r') lire = 1; else if (*o == 'w') ecrire = 1; else if (*o == 'v') x.verbeux = 1;
            else if (*o == 'H' || *o == 'L') x.suivre = *o;
            else if (*o == 'k') x.sans_ecraser = 1; else if (*o == 'd') x.seul = 1;
            else if (*o == 'f' || *o == 'x') {
                char l = *o, *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'f') archive = v; else if (strcmp(v, "ustar")) { dprintf(2, "pax: seul le format ustar est pris en charge\n"); return 1; }
                break;
            } else { dprintf(2, "pax: -%c non pris en charge\n", *o); return 1; }
        }
    }
    struct stat s;
    if (lire && ecrire) {                       /* copie : l'archive passe par un fichier temporaire */
        if (ac - i < 2 || archive) return usage(u);
        const char *dest = av[ac - 1];
        if (stat(dest, &s) || !S_ISDIR(s.st_mode)) { dprintf(2, "pax: %s n'est pas un repertoire\n", dest); return 1; }
        char t[] = "/tmp/paxXXXXXX";
        if ((x.fd = mkstemp(t)) < 0) { echec("pax"); return 1; }
        unlink(t);
        fstat(x.fd, &s); x.archive = s.st_ino;
        for (; i < ac - 1; i++) x.operande = 1, pax_ajoute(&x, av[i]);
        static char zero[1024]; pax_met(&x, zero, 1024);
        lseek(x.fd, 0, SEEK_SET);
        x.archive = 0;
        if (chdir(dest)) { echec(dest); return 1; }
        return pax_parcourt(&x, 1);
    }
    if (ecrire) {
        x.fd = archive ? open(archive, O_WRONLY | O_CREAT | O_TRUNC, 0666) : 1;
        if (x.fd < 0) { echec(archive); return 1; }
        if (archive && !fstat(x.fd, &s)) x.archive = s.st_ino;
        if (i < ac) for (; i < ac; i++) x.operande = 1, pax_ajoute(&x, av[i]);
        else {                                  /* noms lus sur l'entree, sans descendre */
            char *l = NULL; size_t cap = 0; x.seul = 1;
            while (ligne_de(stdin, &l, &cap)) if (*l) pax_ajoute(&x, l);
        }
        static char zero[1024]; pax_met(&x, zero, 1024);
        return erreur;
    }
    x.fd = archive ? open(archive, O_RDONLY) : 0;
    if (x.fd < 0) { echec(archive); return 1; }
    x.motifs = av + i; x.nm = ac - i; x.trouves = calloc(x.nm + 1, sizeof *x.trouves);
    return pax_parcourt(&x, lire);
}
