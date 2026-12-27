/* ---------- cp et mv ---------- */
static int cp_i, cp_p, cp_r, cp_f, cp_suivre;   /* 0 : defaut, 'H', 'L', 'P' */
static struct stat cp_racine;       /* dossier cree en premier : ne pas le recopier dans lui-meme */
static int cp_vu;
static void attributs(const char *vers, const struct stat *s)
{
    struct utimbuf t = { s->st_atime, s->st_mtime };
    if (utime(vers, &t)) echec(vers);
    mode_t m = s->st_mode & 07777;
    if (chown(vers, s->st_uid, s->st_gid)) m &= ~(S_ISUID | S_ISGID);   /* sans droit : pas d'erreur */
    if (chmod(vers, m)) echec(vers);
}
static void copie(const char *de, const char *vers, int profondeur)
{
    struct stat s, d;
    int suit = cp_suivre == 'L' || (cp_suivre == 'H' && !profondeur) || (!cp_suivre && !cp_r);
    if (suit ? stat(de, &s) : lstat(de, &s)) { echec(de); return; }
    int existe = !stat(vers, &d);
    if (S_ISLNK(s.st_mode)) {
        char but[PATH_MAX]; ssize_t n = readlink(de, but, sizeof but - 1);
        if (n < 0) { echec(de); return; }
        but[n] = 0;
        if (!lstat(vers, &d)) {
            if (s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "cp: %s et %s : meme fichier\n", de, vers); erreur = 1; return; }
            if (cp_i && !demande("cp: ecraser", vers)) return;
            if (unlink(vers)) { echec(vers); return; }
        }
        if (symlink(but, vers)) echec(vers); else if (cp_p) lchown(vers, s.st_uid, s.st_gid);
        return;
    }
    if (existe && s.st_dev == d.st_dev && s.st_ino == d.st_ino) { dprintf(2, "cp: %s et %s : meme fichier\n", de, vers); erreur = 1; return; }
    if (S_ISDIR(s.st_mode)) {
        if (!cp_r) { dprintf(2, "cp: %s est un dossier (-R absent)\n", de); erreur = 1; return; }
        if (cp_vu && s.st_dev == cp_racine.st_dev && s.st_ino == cp_racine.st_ino) { dprintf(2, "cp: %s : copie d'un dossier dans lui-meme\n", de); erreur = 1; return; }
        if (existe && !S_ISDIR(d.st_mode)) { dprintf(2, "cp: %s n'est pas un dossier\n", vers); erreur = 1; return; }
        if (!existe && mkdir(vers, (s.st_mode & 0777) | 0700)) { echec(vers); return; }
        if (!cp_vu && !stat(vers, &cp_racine)) cp_vu = 1;
        char **v; int n = contenu(de, &v, 2);
        if (n < 0) { echec(de); return; }
        for (int k = 0; k < n && profondeur < 64; k++) {
            if (!strcmp(v[k], ".") || !strcmp(v[k], "..")) continue;
            char *a = joint(de, v[k]), *b = joint(vers, v[k]); copie(a, b, profondeur + 1); free(a); free(b);
        }
        libere_noms(v, n);
        if (cp_p) attributs(vers, &s);
        else if (!existe) { mode_t u = umask(0); umask(u); chmod(vers, s.st_mode & 0777 & ~u); }
        return;
    }
    if (existe && S_ISDIR(d.st_mode)) { dprintf(2, "cp: %s est un dossier\n", vers); erreur = 1; return; }
    if (existe && cp_i && !demande("cp: ecraser", vers)) return;
    if (cp_r && S_ISFIFO(s.st_mode)) {
        if (existe && unlink(vers)) { echec(vers); return; }
        if (mkfifo(vers, s.st_mode & 0777)) echec(vers); else if (cp_p) attributs(vers, &s);
        return;
    }
    if (cp_r && !S_ISREG(s.st_mode)) { dprintf(2, "cp: %s : fichier special non copie\n", de); erreur = 1; return; }
    int e = open(de, O_RDONLY);
    if (e < 0) { echec(de); return; }
    int f = open(vers, existe ? O_WRONLY | O_TRUNC : O_WRONLY | O_CREAT, s.st_mode & 0777);
    if (f < 0 && existe && cp_f && !unlink(vers)) f = open(vers, O_WRONLY | O_CREAT, s.st_mode & 0777);
    if (f < 0) { echec(vers); close(e); return; }
    copie_flux(e, f); close(e); close(f);
    if (cp_p) attributs(vers, &s);
}
