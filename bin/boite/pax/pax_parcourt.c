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
