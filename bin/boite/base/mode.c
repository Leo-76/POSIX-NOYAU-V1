/* un mode octal ou symbolique ([ugoa][+-=][rwxXst ou ugo],...) applique a un mode de depart */
static int lit_mode(const char *t, mode_t depart, int rep, mode_t *res)
{
    char *f;
    if (*t >= '0' && *t <= '7') {
        long m = strtol(t, &f, 8);
        if (*f || m > 07777) return -1;
        *res = m;
        return 0;
    }
    mode_t m = depart & 07777, masque = umask(0);
    umask(masque);
    for (;;) {
        unsigned qui = 0;
        for (; *t && strchr("ugoa", *t); t++) qui |= *t == 'u' ? 04700 : *t == 'g' ? 02070 : *t == 'o' ? 01007 : 07777;
        if (!*t || !strchr("+-=", *t)) return -1;
        while (*t && strchr("+-=", *t)) {
            char op = *t++;
            unsigned d = 0;
            if (*t && strchr("ugo", *t)) {              /* copie des droits d'une autre classe */
                unsigned c = *t == 'u' ? m >> 6 : *t == 'g' ? m >> 3 : m;
                d = (c & 7) * 0111;
                t++;
            } else for (; *t && strchr("rwxXst", *t); t++)
                d |= *t == 'r' ? 0444 : *t == 'w' ? 0222 : *t == 'x' ? 0111 : *t == 's' ? 06000 : *t == 't' ? 01000
                   : rep || (m & 0111) ? 0111 : 0;
            unsigned vise = qui ? qui : 07777;
            d &= vise;
            if (!qui) d &= ~(unsigned)masque;           /* sans classe, le masque s'applique */
            if (op == '+') m |= d; else if (op == '-') m &= ~d; else m = (m & ~vise) | d;
        }
        if (!*t) break;
        if (*t++ != ',') return -1;
    }
    *res = m;
    return 0;
}
/* appelle f sur chemin puis, avec -R, sur tout ce qu'il contient ;
   suivre : 0 aucun lien (-P), 1 les operandes seulement (-H), 2 tous (-L) */
static void arbre(const char *chemin, int recursif, int suivre, int niveau,
                  void (*f)(const char *, const struct stat *, int))
{
    struct stat s;
    int lien = 0;
    if (lstat(chemin, &s)) { echec(chemin); return; }
    if (S_ISLNK(s.st_mode)) {
        lien = 1;
        if (suivre == 2 || (suivre == 1 && !niveau)) { if (stat(chemin, &s)) { echec(chemin); return; } lien = 0; }
    }
    f(chemin, &s, lien);
    if (!recursif || !S_ISDIR(s.st_mode)) return;
    if (niveau > 30) { dprintf(2, "%s: arborescence trop profonde\n", chemin); erreur = 1; return; }
    DIR *d = opendir(chemin);
    if (!d) { echec(chemin); return; }
    for (struct dirent *e; (e = readdir(d)); ) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
        char p[PATH_MAX];
        if (snprintf(p, sizeof p, "%s/%s", chemin, e->d_name) >= (int)sizeof p) { errno = ENAMETOOLONG; echec(chemin); continue; }
        arbre(p, recursif, suivre, niveau + 1, f);
    }
    closedir(d);
}
