/* ---------- compress, uncompress, zcat ---------- */
/* mode 0 : compress ; 1 : uncompress ; 2 : zcat */
static int fait_compress(int ac, char **av, int mode)
{
    static const char *u = "compress [-cdfv] [-b bits] [fichier...] | uncompress [-cfv] [fichier...] | zcat [fichier...]";
    int i = 1, vers_sortie = mode == 2, force = 0, bavard = 0, bits = 16;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'c') vers_sortie = 1;
            else if (*o == 'f') force = 1;
            else if (*o == 'v') bavard = 1;
            else if (*o == 'd' && mode != 2) mode = 1;
            else if (*o == 'b' && !mode) { char *v = valeur(o, &i, ac, av); if (!v) return usage(u); bits = atoi(v); break; }
            else return usage(u);
        }
    }
    if (bits < 9 || bits > 16) return usage(u);
    int grossi = 0;
    do {
        const char *nom = i < ac && strcmp(av[i], "-") ? av[i] : NULL;
        char entree[PATH_MAX], sortie[PATH_MAX];
        if (nom) {
            size_t l = strlen(nom);
            int suffixe = l > 2 && !strcmp(nom + l - 2, ".Z");
            if (l + 3 > sizeof entree) { dprintf(2, "%s: nom trop long\n", nom); erreur = 1; continue; }
            snprintf(entree, sizeof entree, "%s%s", nom, mode && !suffixe ? ".Z" : "");
            if (!mode) snprintf(sortie, sizeof sortie, "%s.Z", nom);
            else snprintf(sortie, sizeof sortie, "%.*s", (int)strlen(entree) - 2, entree);
        }
        struct stat s, d;
        FILE *e = stdin, *f = stdout;
        if (nom) {
            if (!(e = fopen(entree, "r")) || fstat(fileno(e), &s)) { echec(entree); if (e) fclose(e); continue; }
            if (!vers_sortie) {
                if (!force && !stat(sortie, &d)) { dprintf(2, "%s existe deja (-f pour le remplacer)\n", sortie); erreur = 1; fclose(e); continue; }
                if (!(f = fopen(sortie, "w"))) { echec(sortie); fclose(e); continue; }
            }
        }
        int r = mode ? lzw_decomprime(e, f) : lzw_comprime(e, f, bits);
        if (r) { dprintf(2, "%s: donnees incorrectes\n", nom ? entree : "entree"); erreur = 1; }
        if (fflush(f) || ferror(f)) { echec(nom && !vers_sortie ? sortie : "sortie"); r = -1; }
        if (nom) fclose(e);
        if (!nom || vers_sortie) continue;
        fclose(f);
        if (r || stat(sortie, &d)) { unlink(sortie); continue; }
        if (!mode && !force && d.st_size >= s.st_size) { unlink(sortie); grossi = 1; continue; }    /* rien a gagner */
        chmod(sortie, s.st_mode & 07777);
        struct utimbuf t = { s.st_atime, s.st_mtime };
        utime(sortie, &t);
        if (unlink(entree)) echec(entree);
        if (bavard) dprintf(2, "%s -> %s\n", entree, sortie);
    } while (++i < ac);
    return erreur ? 1 : grossi ? 2 : 0;
}
