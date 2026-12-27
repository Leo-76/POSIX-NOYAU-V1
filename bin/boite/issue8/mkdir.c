/* ---------- mkdir ---------- */
static int fait_mkdir(int ac, char **av)
{
    static const char *u = "mkdir [-p] [-m mode] repertoire...";
    int i = 1, p = 0; const char *mode = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'p') p = 1;
            else if (*o == 'm') { if (!(mode = valeur(o, &i, ac, av))) return usage(u); break; }
            else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    long m = -1;
    if (mode) {
        /* octal, ou clauses symboliques partant de a=rwx */
        char *f; m = strtol(mode, &f, 8);
        if (*f || m < 0 || m > 07777) {
            m = 0777;
            for (const char *s = mode; *s;) {
                int qui = 0;
                for (; *s && strchr("ugoa", *s); s++) qui |= *s == 'u' ? 04700 : *s == 'g' ? 02070 : *s == 'o' ? 01007 : 07777;
                if (!qui) qui = 07777;
                if (!*s || !strchr("+-=", *s)) return usage(u);
                char op = *s++; int droit = 0;
                for (; *s && strchr("rwxst", *s); s++) droit |= *s == 'r' ? 0444 : *s == 'w' ? 0222 : *s == 'x' ? 0111 : *s == 's' ? 06000 : 01000;
                if (op == '+') m |= droit & qui; else if (op == '-') m &= ~(droit & qui); else m = (m & ~qui) | (droit & qui);
                if (*s == ',') s++; else if (*s && !strchr("+-=", *s)) return usage(u);
            }
        }
    }
    for (; i < ac; i++) {
        if (p) {
            char t[PATH_MAX]; struct stat s;
            if (strlen(av[i]) >= sizeof t) { errno = ENAMETOOLONG; echec(av[i]); continue; }
            strcpy(t, av[i]);
            for (char *c = t + 1; *c; c++) if (*c == '/' && c[-1] != '/') {
                *c = 0;
                mode_t avant = umask(0); umask(avant & ~0300);     /* u+wx pour pouvoir continuer */
                if (mkdir(t, 0777) && errno != EEXIST) echec(t);
                umask(avant);
                *c = '/';
            }
            if (!stat(t, &s) && S_ISDIR(s.st_mode)) continue;
        }
        if (mkdir(av[i], 0777)) echec(av[i]);
        else if (m >= 0 && chmod(av[i], m)) echec(av[i]);
    }
    return erreur;
}
