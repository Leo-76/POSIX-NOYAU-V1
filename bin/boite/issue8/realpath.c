static int fait_realpath(int ac, char **av)
{
    static const char *u = "realpath [-E|-e] fichier";
    int i = 1, strict = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-e")) strict = 1; else if (!strcmp(av[i], "-E")) strict = 0; else return usage(u);
    }
    if (ac - i != 1) return usage(u);
    char t[PATH_MAX], c[PATH_MAX];
    if (realpath(av[i], t)) { puts(t); return 0; }
    /* -E : seul le dernier composant peut manquer, apres avoir suivi les liens */
    if (!strict && errno == ENOENT && *av[i] && strlen(av[i]) < sizeof c) {
        strcpy(c, av[i]);
        for (int liens = 0; liens < 8; liens++) {
            size_t n = strlen(c);
            while (n > 1 && c[n - 1] == '/') c[--n] = 0;
            char cible[PATH_MAX], suite[PATH_MAX * 2];
            ssize_t l = readlink(c, cible, sizeof cible - 1);
            char *b = strrchr(c, '/');
            if (l >= 0) {                                /* recommencer depuis la cible du lien */
                cible[l] = 0;
                if (*cible == '/' || !b) snprintf(suite, sizeof suite, "%s", cible);
                else snprintf(suite, sizeof suite, "%.*s/%s", (int)(b - c), c, cible);
                if (strlen(suite) >= sizeof c) break;
                strcpy(c, suite);
                continue;
            }
            if (errno != ENOENT) break;
            const char *nom = b ? b + 1 : c, *parent = !b ? "." : b == c ? "/" : c;
            if (b) *b = 0;
            if (realpath(parent, t)) { printf("%s%s%s\n", t, strcmp(t, "/") ? "/" : "", nom); return 0; }
            break;
        }
        errno = ENOENT;
    }
    echec(av[i]);
    return 1;
}
