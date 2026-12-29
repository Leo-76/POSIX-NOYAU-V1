/* ---------- lecture d'une archive ---------- */
static unsigned long long pax_valeur(const char *s, int n)
{
    unsigned long long v = 0;
    while (n && *s == ' ') s++, n--;
    for (; n && *s >= '0' && *s <= '7'; s++, n--) v = v * 8 + *s - '0';
    return v;
}
static size_t pax_prend(struct pax *x, void *b, size_t n)
{
    char *p = b; size_t k = 0;
    while (k < n) {
        if (x->lu == x->rempli) {
            ssize_t r = read(x->fd, x->tampon, x->bloc);
            if (r <= 0) break;
            x->rempli = r; x->lu = 0;
        }
        size_t l = x->rempli - x->lu; if (l > n - k) l = n - k;
        if (p) memcpy(p + k, x->tampon + x->lu, l);
        x->lu += l; k += l;
    }
    x->position += k;
    return k;
}
static int pax_saute(struct pax *x, long long n)
{
    return n > 0 && pax_prend(x, NULL, n) != (size_t)n ? -1 : 0;
}
static void pax_etendu(char *d, size_t n, struct membre *m, int *vu_nom, int *vu_lien)
{
    for (char *p = d; p < d + n;) {
        char *f; size_t l = strtoul(p, &f, 10);
        if (!l || p + l > d + n || *f != ' ') break;
        char *mot = f + 1, *e = memchr(mot, '=', p + l - mot);
        if (e) {
            p[l - 1] = 0; *e++ = 0;
            if (!strcmp(mot, "path")) snprintf(m->nom, sizeof m->nom, "%s", e), *vu_nom = 1;
            else if (!strcmp(mot, "linkpath")) snprintf(m->lien, sizeof m->lien, "%s", e), *vu_lien = 1;
            else if (!strcmp(mot, "size")) m->taille = strtoll(e, 0, 10);
            else if (!strcmp(mot, "mtime")) m->date = strtoll(e, 0, 10);
            else if (!strcmp(mot, "atime")) m->acces = strtoll(e, 0, 10);
            else if (!strcmp(mot, "uid")) m->uid = strtoul(e, 0, 10);
            else if (!strcmp(mot, "gid")) m->gid = strtoul(e, 0, 10);
            else if (!strcmp(mot, "uname")) snprintf(m->prop, sizeof m->prop, "%s", e);
            else if (!strcmp(mot, "gname")) snprintf(m->groupe, sizeof m->groupe, "%s", e);
        }
        p += l;
    }
}
/* lit l'en-tete suivant ; 1 : un membre, 0 : fin de l'archive, -1 : archive fausse.
   *reste recoit les octets de donnees (bourrage compris) qui suivent. */
static int pax_suivant(struct pax *x, struct membre *m, long long *reste)
{
    memset(m, 0, sizeof *m);
    if (x->format == PAX_CPIO) {
        char h[76];
        if (pax_prend(x, h, 76) != 76 || memcmp(h, "070707", 6)) return -1;
        m->dev = pax_valeur(h + 6, 6); m->ino = pax_valeur(h + 12, 6);
        unsigned long mode = pax_valeur(h + 18, 6);
        m->mode = mode & 07777; m->uid = pax_valeur(h + 24, 6); m->gid = pax_valeur(h + 30, 6); m->nliens = pax_valeur(h + 36, 6);
        m->date = pax_valeur(h + 48, 11); size_t ln = pax_valeur(h + 59, 6); m->taille = pax_valeur(h + 65, 11);
        if (!ln || ln >= sizeof m->nom || pax_prend(x, m->nom, ln) != ln) return -1;
        m->nom[ln - 1] = 0;
        if (!strcmp(m->nom, "TRAILER!!!")) return 0;
        m->genre = (mode & 0170000) == 040000 ? 'd' : (mode & 0170000) == 0120000 ? 's' : (mode & 0170000) == 010000 ? 'p' : 'f';
        *reste = m->taille;
        if (m->genre == 's') {
            if (m->taille >= (long long)sizeof m->lien || pax_prend(x, m->lien, m->taille) != (size_t)m->taille) return -1;
            m->taille = *reste = 0;
        }
        return 1;
    }
    struct entete h; static char d[3 * PATH_MAX];
    int vu_nom = 0, vu_lien = 0;
    static struct membre e;
    memset(&e, 0, sizeof e); e.taille = e.date = e.acces = -1; e.uid = e.gid = -1;
    for (;;) {
        size_t r = pax_prend(x, &h, 512);
        if (r != 512) return -1;
        if (!h.nom[0] && !h.prefixe[0]) return 0;
        if (memcmp(h.magie, TMAGIC, 5) || pax_valeur(h.somme, 8) != pax_somme(&h)) return -1;
        if (h.genre != 'x' && h.genre != 'g') break;
        size_t n = pax_valeur(h.taille, 12);
        if (n >= sizeof d || pax_prend(x, d, n) != n || pax_saute(x, (512 - n % 512) % 512)) return -1;
        d[n] = 0;
        if (h.genre == 'x') pax_etendu(d, n, &e, &vu_nom, &vu_lien);
        x->format = PAX_PAX;
    }
    if (h.prefixe[0]) snprintf(m->nom, sizeof m->nom, "%.155s/%.100s", h.prefixe, h.nom); else snprintf(m->nom, sizeof m->nom, "%.100s", h.nom);
    snprintf(m->lien, sizeof m->lien, "%.100s", h.lien);
    if (vu_nom) strcpy(m->nom, e.nom);
    if (vu_lien) strcpy(m->lien, e.lien);
    m->mode = pax_valeur(h.mode, 8) & 07777;
    m->uid = e.uid != (uid_t)-1 ? e.uid : pax_valeur(h.uid, 8);
    m->gid = e.gid != (gid_t)-1 ? e.gid : pax_valeur(h.gid, 8);
    m->taille = e.taille >= 0 ? e.taille : (long long)pax_valeur(h.taille, 12);
    m->date = e.date >= 0 ? e.date : (time_t)pax_valeur(h.date, 12);
    m->acces = e.acces >= 0 ? e.acces : m->date;
    snprintf(m->prop, sizeof m->prop, "%.31s", *e.prop ? e.prop : h.prop);
    snprintf(m->groupe, sizeof m->groupe, "%.31s", *e.groupe ? e.groupe : h.groupe);
    m->genre = h.genre == DIRTYPE ? 'd' : h.genre == SYMTYPE ? 's' : h.genre == LNKTYPE ? 'l' : h.genre == FIFOTYPE ? 'p' :
               h.genre == REGTYPE || h.genre == AREGTYPE || h.genre == CONTTYPE ? 'f' : '?';
    if (m->genre != 'f' && m->genre != '?') m->taille = 0;
    *reste = (m->taille + 511) / 512 * 512;
    return 1;
}
/* devine le format d'apres les premiers octets, sans les consommer */
static void pax_devine(struct pax *x)
{
    ssize_t r;
    while (x->rempli < 512 && (r = read(x->fd, x->tampon + x->rempli, x->bloc - x->rempli)) > 0) x->rempli += r;
    x->format = x->rempli >= 6 && !memcmp(x->tampon, "070707", 6) ? PAX_CPIO : PAX_USTAR;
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
            if (!fnmatch(x->motifs[i], t, FNM_PATHNAME | FNM_PERIOD)) {
                /* -n : un seul membre par motif (avec ce qu'il contient si c'est un repertoire) */
                if (x->premier && !x->contraire && x->trouves[i] && !strcmp(t, nom)) break;
                x->trouves[i] = 1; return !x->contraire;
            }
            char *b = strrchr(t, '/');
            if (x->seul || !b) break;
            *b = 0;
        }
    }
    return x->contraire;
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
    char t[PATH_MAX]; struct stat s;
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
/* une ligne de la liste detaillee, ou selon -o listopt=... : %(mot)s, %F, %M, %L */
static void pax_liste(struct pax *x, const struct membre *m)
{
    mode_t type = m->genre == 'd' ? S_IFDIR : m->genre == 'p' ? S_IFIFO : m->genre == 's' ? S_IFLNK : S_IFREG;
    char d[32], md[11]; time_t t = m->date;
    strftime(d, sizeof d, "%b %e %H:%M", localtime(&t));
    droits(type | m->mode, md);
    if (!x->listopt) {
        printf("%s %u %u %lld %s %s%s%s\n", md, m->uid, m->gid, m->taille, d, m->nom,
               m->genre == 'l' ? " == " : m->genre == 's' ? " -> " : "", m->genre == 'l' || m->genre == 's' ? m->lien : "");
        return;
    }
    for (const char *f = x->listopt; *f; f++) {
        if (*f == '\\' && f[1]) { f++; putchar(*f == 'n' ? '\n' : *f == 't' ? '\t' : *f); continue; }
        if (*f != '%' || !f[1]) { putchar(*f); continue; }
        f++;
        char mot[32] = ""; const char *g = strchr(f, ')');
        if (*f == '(' && g && g - f - 1 < (int)sizeof mot) { memcpy(mot, f + 1, g - f - 1); mot[g - f - 1] = 0; f = g + 1; }
        char c = *f;
        if (c == '%') putchar('%');
        else if (c == 'M') fputs(md, stdout);
        else if (c == 'F' || !strcmp(mot, "path") || !strcmp(mot, "name")) fputs(m->nom, stdout);
        else if (c == 'L') { fputs(m->nom, stdout); if (m->genre == 's') printf(" -> %s", m->lien); }
        else if (!strcmp(mot, "linkpath")) fputs(m->lien, stdout);
        else if (!strcmp(mot, "size")) printf("%lld", m->taille);
        else if (!strcmp(mot, "uid")) printf("%u", m->uid);
        else if (!strcmp(mot, "gid")) printf("%u", m->gid);
        else if (!strcmp(mot, "uname")) fputs(m->prop, stdout);
        else if (!strcmp(mot, "gname")) fputs(m->groupe, stdout);
        else if (!strcmp(mot, "mtime")) { if (c == 'T') fputs(d, stdout); else printf("%lld", (long long)m->date); }
        if (!c) break;
    }
    putchar('\n');
}
/* dates, droits et proprietaire selon -p */
static void pax_attributs(struct pax *x, const char *nom, mode_t mode, uid_t uid, gid_t gid, time_t date, time_t acces, int lien)
{
    if (x->garde_proprio) {
        if (lchown(nom, uid, gid)) { echec(nom); mode &= 0777; }
    }
    if (lien) return;
    if (x->garde_perms || x->garde_proprio) { if (chmod(nom, mode & (x->garde_proprio ? 07777 : 01777))) echec(nom); }
    struct timespec t[2] = { { x->garde_acces ? acces : 0, x->garde_acces ? 0 : UTIME_OMIT }, { x->garde_date ? date : 0, x->garde_date ? 0 : UTIME_OMIT } };
    if (utimensat(AT_FDCWD, nom, t, 0)) echec(nom);
}
/* les repertoires recoivent leurs attributs apres leur contenu */
static void pax_note_rep(struct pax *x, const char *nom, mode_t mode, time_t date, time_t acces)
{
    if (x->nreps == x->capreps) x->reps = realloc(x->reps, (x->capreps = x->capreps * 2 + 16) * sizeof *x->reps);
    x->reps[x->nreps].nom = strdup(nom); x->reps[x->nreps].mode = mode; x->reps[x->nreps].date = date; x->reps[x->nreps++].acces = acces;
}
static int pax_parcourt(struct pax *x, int extraire)
{
    static struct membre m; long long reste = 0; int r, vus = 0;
    pax_devine(x);
    while ((r = pax_suivant(x, &m, &reste)) > 0) {
        vus++;
        size_t n = strlen(m.nom);
        while (n > 1 && m.nom[n - 1] == '/') m.nom[--n] = 0;
        int choisi = pax_choisi(x, m.nom), f = -1;
        if (choisi) choisi = pax_substitue(x, m.nom) && pax_demande(x, m.nom);
        if (choisi && !extraire) {
            if (x->verbeux) pax_liste(x, &m); else puts(m.nom);
        } else if (choisi) {
            struct stat s; int existe = !lstat(m.nom, &s);
            if (!pax_sur(m.nom) || pax_traverse(m.nom) || (m.genre == 'l' && (!pax_sur(m.lien) || pax_traverse(m.lien)))) { dprintf(2, "pax: nom refuse : %s\n", m.nom); erreur = 1; }
            else if (!(existe && (x->sans_ecraser || (x->plus_neuf && s.st_mtime >= m.date)))) {
                if (x->verbeux) dprintf(2, "%s\n", m.nom);
                pax_parents(m.nom);
                mode_t mode = x->garde_perms || x->garde_proprio ? m.mode : m.mode & 0777;
                const char *autre = x->format == PAX_CPIO && m.genre == 'f' && m.nliens > 1 ? pax_lien_connu(x, m.dev, m.ino) : NULL;
                if (m.genre == 'd') {
                    if (mkdir(m.nom, mode | 0700) && errno != EEXIST) echec(m.nom);
                    else pax_note_rep(x, m.nom, mode, m.date, m.acces), x->reps[x->nreps - 1].mode = mode;
                } else {
                    if (existe) unlink(m.nom);
                    if (m.genre == 'l') { if (link(m.lien, m.nom)) echec(m.nom); }
                    else if (autre) { if (link(autre, m.nom)) echec(m.nom); }
                    else if (m.genre == 's') { if (symlink(m.lien, m.nom)) echec(m.nom); else pax_attributs(x, m.nom, mode, m.uid, m.gid, m.date, m.acces, 1); }
                    else if (m.genre == 'p') { if (mkfifo(m.nom, mode)) echec(m.nom); else pax_attributs(x, m.nom, mode, m.uid, m.gid, m.date, m.acces, 0); }
                    else if (m.genre == 'f') {
                        if ((f = open(m.nom, O_WRONLY | O_CREAT | O_EXCL, mode & 0777)) < 0) echec(m.nom);
                        else if (x->format == PAX_CPIO && m.nliens > 1) pax_retient_lien(x, m.dev, m.ino, m.nom);
                    } else { dprintf(2, "pax: type non pris en charge : %s\n", m.nom); erreur = 1; }
                }
            }
        }
        long long donnees = m.genre == 'f' ? m.taille : 0;
        while (reste > 0) {
            char b[512];
            size_t k = reste < 512 ? reste : 512;
            if (pax_prend(x, b, k) != k) { dprintf(2, "pax: archive tronquee\n"); return 1; }
            size_t u = donnees < (long long)k ? donnees : (long long)k;
            if (f >= 0 && u && write(f, b, u) != (ssize_t)u) { echec(m.nom); close(f); f = -1; }
            reste -= k; donnees -= u;
        }
        if (f >= 0) { close(f); pax_attributs(x, m.nom, m.mode, m.uid, m.gid, m.date, m.acces, 0); }
    }
    for (int i = x->nreps - 1; i >= 0; i--) pax_attributs(x, x->reps[i].nom, x->reps[i].mode, -1, -1, x->reps[i].date, x->reps[i].acces, 0);
    if (r < 0) { dprintf(2, vus ? "pax: archive tronquee ou abimee\n" : "pax: format d'archive non reconnu\n"); return 1; }
    if (!x->contraire) for (int i = 0; i < x->nm; i++) if (!x->trouves[i]) { dprintf(2, "pax: absent de l'archive : %s\n", x->motifs[i]); erreur = 1; }
    return erreur;
}
