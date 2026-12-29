/* ---------- compress, uncompress, zcat ---------- */
/* algorithme DEFLATE, au format gzip : le code est celui de bsd/usr.bin/gzip */
static int z_entree = -1, z_sortie = -1, z_compte;
static unsigned z_crc;
static unsigned long z_total;
long gz_entree(unsigned char *t, long n)
{
    ssize_t k = read(z_entree, t, n);
    if (k > 0 && z_compte) z_crc = crc32_ajoute(z_crc, t, k), z_total += k;
    return k;
}
int gz_sortie(const unsigned char *t, long n)
{
    if (!z_compte) z_crc = crc32_ajoute(z_crc, t, n), z_total += n;
    while (n > 0) { ssize_t k = write(z_sortie, t, n); if (k <= 0) return -1; t += k; n -= k; }
    return 0;
}
static int z_octet(void) { unsigned char c; return read(z_entree, &c, 1) == 1 ? c : -1; }
static int gz_comprime(int e, int s, int niveau, long date)
{
    unsigned char h[10] = { 31, 139, 8, 0, date, date >> 8, date >> 16, date >> 24, niveau == 9 ? 2 : niveau == 1 ? 4 : 0, 3 };
    z_entree = e; z_sortie = s; z_compte = 1; z_crc = 0; z_total = 0;
    if (write(s, h, 10) != 10 || deflate_flux(niveau)) return -1;
    unsigned char q[8] = { z_crc, z_crc >> 8, z_crc >> 16, z_crc >> 24, z_total, z_total >> 8, z_total >> 16, z_total >> 24 };
    return write(s, q, 8) == 8 ? 0 : -1;
}
/* les deux premiers octets (31, 139) sont deja lus ; plusieurs membres bout a bout sont admis */
static int gz_decomprime(int e, int s)
{
    z_entree = e; z_sortie = s; z_compte = 0;
    for (;;) {
        if (z_octet() != 8) return -1;
        int drap = z_octet();
        if (drap < 0 || drap & 0xE0) return -1;
        for (int i = 0; i < 6; i++) z_octet();
        if (drap & 4) { int n = z_octet(); n |= z_octet() << 8; while (n-- > 0 && z_octet() >= 0) { } }
        if (drap & 8) while (z_octet() > 0) { }
        if (drap & 16) while (z_octet() > 0) { }
        if (drap & 2) z_octet(), z_octet();
        z_crc = 0; z_total = 0;
        if (inflate_flux(z_octet)) return -1;
        unsigned long v[2] = { 0, 0 };
        for (int i = 0; i < 8; i++) { int c = z_octet(); if (c < 0) return -1; v[i / 4] |= (unsigned long)c << 8 * (i % 4); }
        if (v[0] != z_crc || v[1] != (z_total & 0xFFFFFFFFUL)) return -1;
        if (z_octet() != 31 || z_octet() != 139) return 0;
    }
}
/* mode 0 : compress ; 1 : uncompress ; 2 : zcat */
static int fait_compress(int ac, char **av, int mode)
{
    static const char *u = "compress [-cdfgv] [-b n] [-m lzw|deflate|gzip] [fichier...] | uncompress [-cfv] [fichier...] | zcat [fichier...]";
    int i = 1, vers_sortie = mode == 2, force = 0, bavard = 0, n = 0, deflate = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'c') vers_sortie = 1;
            else if (*o == 'f') force = 1;
            else if (*o == 'v') bavard = 1;
            else if (*o == 'd' && mode != 2) mode = 1;
            else if (*o == 'g' && mode != 2) deflate = 1;
            else if (*o == 'm' && mode != 2) {
                char *v = valeur(o, &i, ac, av);
                if (!v) return usage(u);
                if (!strcmp(v, "lzw")) deflate = 0;
                else if (!strcmp(v, "deflate") || !strcmp(v, "gzip")) deflate = 1;
                else { dprintf(2, "compress: algorithme non pris en charge : %s\n", v); return 3; }
                break;
            } else if (*o == 'b' && !mode) { char *v = valeur(o, &i, ac, av); if (!v) return usage(u); n = atoi(v); if (!n) return usage(u); break; }
            else return usage(u);
        }
    }
    if (n && (deflate ? n < 1 || n > 9 : n < 9 || n > 16)) return usage(u);
    int grossi = 0;
    do {
        const char *nom = i < ac && strcmp(av[i], "-") ? av[i] : NULL;
        char entree[PATH_MAX], sortie[PATH_MAX];
        struct stat s, d;
        if (nom) {
            size_t l = strlen(nom);
            if (l + 4 > sizeof entree) { dprintf(2, "%s: nom trop long\n", nom); erreur = 1; continue; }
            if (!mode) {
                snprintf(entree, sizeof entree, "%s", nom);
                snprintf(sortie, sizeof sortie, "%s%s", nom, deflate ? ".gz" : ".Z");
            } else {                            /* le nom donne avec ou sans son suffixe */
                int sz = l > 2 && !strcmp(nom + l - 2, ".Z") ? 2 : l > 3 && !strcmp(nom + l - 3, ".gz") ? 3 : 0;
                snprintf(entree, sizeof entree, "%s", nom);
                if (!sz) {
                    snprintf(entree, sizeof entree, "%s.Z", nom); sz = 2;
                    if (stat(entree, &s)) snprintf(entree, sizeof entree, "%s.gz", nom), sz = 3;
                }
                snprintf(sortie, sizeof sortie, "%.*s", (int)strlen(entree) - sz, entree);
            }
        }
        int e = 0, f = 1;
        if (nom) {
            if ((e = open(entree, O_RDONLY)) < 0 || fstat(e, &s)) { echec(entree); if (e >= 0) close(e); continue; }
            if (!vers_sortie) {
                if (!force && !stat(sortie, &d)) {
                    int oui = 0;
                    if (isatty(0)) {
                        char r[16] = "";
                        dprintf(2, "%s existe, le remplacer ? (y/n) ", sortie);
                        ssize_t k = read(0, r, sizeof r - 1);
                        oui = k > 0 && (*r == 'y' || *r == 'Y');
                    } else dprintf(2, "%s existe deja (-f pour le remplacer)\n", sortie);
                    if (!oui) { erreur = 1; close(e); continue; }
                }
                if ((f = open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0600)) < 0) { echec(sortie); close(e); continue; }
            }
        }
        int r;
        if (!mode && deflate) r = gz_comprime(e, f, n ? n : 6, nom ? s.st_mtime : 0);
        else {
            unsigned char m[2] = { 0, 0 };
            int gz = mode && read(e, m, 2) == 2 && m[0] == 31 && m[1] == 139;
            if (gz) r = gz_decomprime(e, f);
            else {
                FILE *fe = fdopen(dup(e), "r"), *fs = fdopen(dup(f), "w");
                r = !fe || !fs || (mode && !(m[0] == 0x1f && m[1] == 0x9d)) ? -1 : mode ? lzw_decomprime(fe, fs) : lzw_comprime(fe, fs, n ? n : 16);
                if (fe) fclose(fe);
                if (fs && fclose(fs)) r = -1;
            }
        }
        if (r) { dprintf(2, "%s: %s\n", nom ? entree : "entree", mode ? "donnees incorrectes" : "echec"); erreur = 1; }
        if (nom) close(e);
        if (!nom || vers_sortie) continue;
        if (close(f)) r = -1;
        if (r || stat(sortie, &d)) { unlink(sortie); continue; }
        if (!mode && !force && d.st_size >= s.st_size) { unlink(sortie); grossi = 1; continue; }    /* rien a gagner */
        chmod(sortie, s.st_mode & 07777);
        if (!geteuid()) chown(sortie, s.st_uid, s.st_gid);
        struct utimbuf t = { s.st_atime, s.st_mtime };
        utime(sortie, &t);
        if (unlink(entree)) echec(entree);
        if (bavard) {
            long plein = mode ? d.st_size : s.st_size, court = mode ? s.st_size : d.st_size;
            dprintf(2, "%s -> %s : gain %ld %%\n", entree, sortie, plein > 0 ? (plein - court) * 100 / plein : 0);
        }
    } while (++i < ac);
    return erreur ? 1 : grossi ? 2 : 0;
}
