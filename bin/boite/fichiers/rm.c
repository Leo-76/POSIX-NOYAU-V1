/* ---------- rm ---------- */
static int rm_f, rm_i, rm_r, rm_d, rm_v;
static void efface(const char *p, int profondeur)
{
    struct stat s;
    if (lstat(p, &s)) { if (!(rm_f && errno == ENOENT)) echec(p); return; }
    int dossier = S_ISDIR(s.st_mode);
    if (dossier && !rm_r && !rm_d) { dprintf(2, "rm: %s est un dossier\n", p); erreur = 1; return; }
    int protege = !rm_f && isatty(0) && !S_ISLNK(s.st_mode) && access(p, W_OK);
    if (dossier && rm_r) {
        char **v; int n = contenu(p, &v, 2);
        if (n < 0) { echec(p); return; }
        int utiles = 0;
        for (int k = 0; k < n; k++) utiles += strcmp(v[k], ".") && strcmp(v[k], "..");
        if (utiles && (rm_i || protege) && !demande("rm: parcourir", p)) { libere_noms(v, n); return; }
        for (int k = 0; k < n && profondeur < 64; k++) {
            if (!strcmp(v[k], ".") || !strcmp(v[k], "..")) continue;
            char *c = joint(p, v[k]); efface(c, profondeur + 1); free(c);
        }
        libere_noms(v, n);
    }
    if ((rm_i || protege) && !demande("rm: supprimer", p)) return;
    if (dossier ? rmdir(p) : unlink(p)) echec(p);
    else if (rm_v) printf("%s supprime\n", p);
}
static int fait_rm(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'f') rm_f = 1, rm_i = 0; else if (*o == 'i') rm_i = 1, rm_f = 0;
            else if (*o == 'r' || *o == 'R') rm_r = 1;
            else if (*o == 'd') rm_d = 1; else if (*o == 'v') rm_v = 1;
            else { dprintf(2, "rm: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (i == ac && !rm_f) { dprintf(2, "usage: rm [-dfiRrv] fichier...\n"); return 2; }
    struct stat racine; stat("/", &racine);
    for (; i < ac; i++) {
        const char *b = dernier(av[i]); struct stat s;
        if (!strcmp(b, ".") || !strcmp(b, "..") || (!lstat(av[i], &s) && s.st_dev == racine.st_dev && s.st_ino == racine.st_ino)) {
            dprintf(2, "rm: refus de supprimer %s\n", av[i]); erreur = 1; continue;
        }
        efface(av[i], 0);
    }
    return erreur;
}
