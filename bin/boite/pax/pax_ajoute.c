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
