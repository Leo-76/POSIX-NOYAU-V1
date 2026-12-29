/* ---------- ecriture d'une archive ---------- */
static void pax_octal(char *d, int n, unsigned long long v)
{
    d[n - 1] = 0;
    for (int i = n - 2; i >= 0; i--) d[i] = '0' + (v & 7), v >>= 3;
}
static unsigned pax_somme(const struct entete *h)
{
    const unsigned char *p = (const unsigned char *)h; unsigned s = 0;
    for (int i = 0; i < 512; i++) s += i >= 148 && i < 156 ? ' ' : p[i];
    return s;
}
static void pax_vide(struct pax *x)
{
    if (x->rempli && write(x->fd, x->tampon, x->rempli) != (ssize_t)x->rempli) { echec("pax: ecriture"); exit(1); }
    x->rempli = 0;
}
static void pax_met(struct pax *x, const void *b, size_t n)
{
    const char *p = b;
    x->position += n;
    while (n) {
        size_t k = x->bloc - x->rempli; if (k > n) k = n;
        memcpy(x->tampon + x->rempli, p, k); x->rempli += k; p += k; n -= k;
        if (x->rempli == x->bloc) pax_vide(x);
    }
}
static void pax_bourre(struct pax *x, size_t a)          /* zeros jusqu'au multiple de a */
{
    static const char zero[512];
    size_t r = x->position % a;
    if (r) pax_met(x, zero, a - r);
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
static void pax_entete_ustar(struct pax *x, struct entete *h, const struct membre *m, char genre, long long taille)
{
    pax_octal(h->mode, 8, m->mode & 07777); pax_octal(h->uid, 8, m->uid & 07777777); pax_octal(h->gid, 8, m->gid & 07777777);
    pax_octal(h->taille, 12, taille); pax_octal(h->date, 12, m->date);
    h->genre = genre;
    memcpy(h->magie, TMAGIC, TMAGLEN); memcpy(h->version, TVERSION, TVERSLEN);
    strncpy(h->prop, m->prop, 31); strncpy(h->groupe, m->groupe, 31);
    pax_octal(h->somme, 7, pax_somme(h)); h->somme[7] = ' ';
    pax_met(x, h, 512);
}
/* enregistrement "longueur mot=valeur\n" de l'en-tete etendu */
static void pax_note(struct pax *x, char *d, size_t cap, size_t *n, const char *mot, const char *val)
{
    for (int i = 0; i < x->neff; i++) if (!fnmatch(x->efface[i], mot, 0)) return;
    size_t base = strlen(mot) + strlen(val) + 3, l = base + 1;
    for (;;) { char t[24]; size_t l2 = base + snprintf(t, sizeof t, "%zu", l); if (l2 == l) break; l = l2; }
    if (*n + l < cap) *n += snprintf(d + *n, cap - *n, "%zu %s=%s\n", l, mot, val);
}
/* ecrit l'en-tete (ou les en-tetes) d'un membre ; 0, ou -1 s'il ne tient pas dans le format */
static int pax_entete(struct pax *x, const struct membre *m)
{
    long long taille = m->genre == 'f' ? m->taille : m->genre == 's' && x->format == PAX_CPIO ? (long long)strlen(m->lien) : 0;
    if (x->format == PAX_CPIO) {
        static const int types[] = { 0100000, 040000, 0120000, 010000 };
        int type = types[m->genre == 'd' ? 1 : m->genre == 's' ? 2 : m->genre == 'p' ? 3 : 0];
        char h[77];
        if (taille > 077777777777LL) return -1;
        snprintf(h, sizeof h, "070707%06lo%06lo%06lo%06lo%06lo%06lo%06o%011llo%06lo%011llo",
                 m->dev & 0777777, m->ino & 0777777, (unsigned long)(type | (m->mode & 07777)), (unsigned long)m->uid & 0777777,
                 (unsigned long)m->gid & 0777777, m->nliens & 0777777, 0, (long long)m->date, (unsigned long)strlen(m->nom) + 1, taille);
        pax_met(x, h, 76); pax_met(x, m->nom, strlen(m->nom) + 1);
        return 0;
    }
    char nom[PATH_MAX + 2];
    snprintf(nom, sizeof nom, "%s%s", m->nom, m->genre == 'd' ? "/" : "");
    struct entete h; memset(&h, 0, sizeof h);
    char genre = m->genre == 'd' ? DIRTYPE : m->genre == 's' ? SYMTYPE : m->genre == 'l' ? LNKTYPE : m->genre == 'p' ? FIFOTYPE : REGTYPE;
    int coupe = pax_nomme(&h, nom), lien_long = strlen(m->lien) > 100;
    if (x->format == PAX_PAX) {
        static char d[3 * PATH_MAX]; size_t n = 0; char t[32];
        if (coupe) pax_note(x, d, sizeof d, &n, "path", m->nom);
        if (lien_long) pax_note(x, d, sizeof d, &n, "linkpath", m->lien);
        if (taille > 077777777777LL) { snprintf(t, sizeof t, "%lld", taille); pax_note(x, d, sizeof d, &n, "size", t); }
        if (m->uid > 07777777) { snprintf(t, sizeof t, "%u", m->uid); pax_note(x, d, sizeof d, &n, "uid", t); }
        if (m->gid > 07777777) { snprintf(t, sizeof t, "%u", m->gid); pax_note(x, d, sizeof d, &n, "gid", t); }
        if (x->temps_pax) {
            snprintf(t, sizeof t, "%lld", (long long)m->date); pax_note(x, d, sizeof d, &n, "mtime", t);
            snprintf(t, sizeof t, "%lld", (long long)m->acces); pax_note(x, d, sizeof d, &n, "atime", t);
        }
        for (int i = 0; i < x->nimp; i++) {
            const char *e = strstr(x->impose[i], ":="); char mot[64];
            if (!e || e - x->impose[i] >= (int)sizeof mot) continue;
            memcpy(mot, x->impose[i], e - x->impose[i]); mot[e - x->impose[i]] = 0;
            pax_note(x, d, sizeof d, &n, mot, e + 2);
        }
        if (n) {
            struct entete e; struct membre f = *m;
            memset(&e, 0, sizeof e);
            snprintf(e.nom, sizeof e.nom, "PaxHeaders/%.80s", strrchr(m->nom, '/') ? strrchr(m->nom, '/') + 1 : m->nom);
            f.mode = 0644;
            pax_entete_ustar(x, &e, &f, 'x', n);
            pax_met(x, d, n); pax_bourre(x, 512);
        }
        if (coupe) { memset(h.nom, 0, sizeof h.nom); strncpy(h.nom, m->nom, 99); }
    } else {
        if (coupe || lien_long || taille > 077777777777LL) return -1;
    }
    memcpy(h.lien, m->lien, strnlen(m->lien, 100));
    pax_entete_ustar(x, &h, m, genre, taille);
    return 0;
}
static void pax_ajoute(struct pax *x, const char *chemin)
{
    struct stat s; static struct membre m;
    int operande = x->operande;
    if (((x->suivre == 'L' || (x->suivre == 'H' && x->operande)) && !stat(chemin, &s)) ? 0 : lstat(chemin, &s)) { echec(chemin); return; }
    x->operande = 0;
    if (x->archive && s.st_ino == x->archive) return;           /* l'archive elle-meme */
    if (operande) x->disque = s.st_dev;
    else if (x->un_disque && s.st_dev != x->disque) return;     /* -X */
    int rep = S_ISDIR(s.st_mode);
    if (!rep && !S_ISFIFO(s.st_mode) && !S_ISREG(s.st_mode) && !S_ISLNK(s.st_mode)) { dprintf(2, "pax: type non archive : %s\n", chemin); return; }
    char nom[PATH_MAX];
    snprintf(nom, sizeof nom, "%s", chemin);
    for (size_t n = strlen(nom); n > 1 && nom[n - 1] == '/';) nom[--n] = 0;
    int pris = pax_substitue(x, nom) && pax_demande(x, nom);
    if (x->plus_neuf) for (int i = 0; i < x->ndans; i++) if (!strcmp(x->dans[i].nom, nom) && x->dans[i].date >= s.st_mtime) pris = 0;
    if (pris) {
        memset(&m, 0, sizeof m);
        strcpy(m.nom, nom);
        m.genre = rep ? 'd' : S_ISFIFO(s.st_mode) ? 'p' : S_ISLNK(s.st_mode) ? 's' : 'f';
        m.mode = s.st_mode & 07777; m.uid = s.st_uid; m.gid = s.st_gid; m.date = s.st_mtime; m.acces = s.st_atime;
        m.taille = m.genre == 'f' ? s.st_size : 0; m.dev = s.st_dev; m.ino = s.st_ino; m.nliens = s.st_nlink;
        struct passwd *p = getpwuid(s.st_uid); if (p) snprintf(m.prop, sizeof m.prop, "%s", p->pw_name);
        struct group *g = getgrgid(s.st_gid); if (g) snprintf(m.groupe, sizeof m.groupe, "%s", g->gr_name);
        if (m.genre == 's') {
            ssize_t n = readlink(chemin, m.lien, sizeof m.lien - 1);
            if (n < 0) { echec(chemin); return; }
        }
        /* cpio repete les donnees de chaque nom ; les autres notent un lien */
        if (x->format != PAX_CPIO && m.genre == 'f' && s.st_nlink > 1) {
            const char *a = pax_lien_connu(x, s.st_dev, s.st_ino);
            if (a) m.genre = 'l', snprintf(m.lien, sizeof m.lien, "%s", a), m.taille = 0;
            else pax_retient_lien(x, s.st_dev, s.st_ino, nom);
        }
        int f = -1;
        if (m.genre == 'f' && (f = open(chemin, O_RDONLY)) < 0) { echec(chemin); return; }
        if (x->verbeux) dprintf(2, "%s\n", m.nom);
        long long reste = m.taille; char genre = m.genre;
        if (pax_entete(x, &m)) { dprintf(2, "pax: %s ne tient pas dans ce format (voir -x pax)\n", chemin); erreur = 1; }
        else {
            if (genre == 's' && x->format == PAX_CPIO) pax_met(x, m.lien, strlen(m.lien));
            while (reste > 0) {
                char b[512];
                size_t veut = reste < 512 ? reste : 512;
                ssize_t r = read(f, b, veut);
                if (r <= 0) { dprintf(2, "pax: %s a raccourci\n", chemin); erreur = 1; memset(b, 0, sizeof b); r = veut; }
                pax_met(x, b, r); reste -= r;
            }
            if (x->format != PAX_CPIO) pax_bourre(x, 512);
        }
        if (f >= 0) close(f);
        if (x->garde_acces) { struct timespec t[2] = { { s.st_atime, 0 }, { 0, UTIME_OMIT } }; utimensat(AT_FDCWD, chemin, t, 0); }
    }
    if (!rep || x->seul) return;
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
static void pax_fin_archive(struct pax *x)
{
    static const char zero[1024];
    if (x->format == PAX_CPIO) {
        struct membre m; memset(&m, 0, sizeof m);
        strcpy(m.nom, "TRAILER!!!"); m.genre = 'f'; m.nliens = 1;
        pax_entete(x, &m);
    } else pax_met(x, zero, 1024);
    size_t r = x->rempli % x->bloc;
    if (r) { memset(x->tampon + x->rempli, 0, x->bloc - r); x->rempli += x->bloc - r; }
    pax_vide(x);
}
