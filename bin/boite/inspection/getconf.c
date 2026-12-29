/* ---------- getconf ---------- */
static int fait_getconf(int ac, char **av)
{
    static const struct { const char *n; int genre; long v; } t[] = {
        { "ARG_MAX", 0, _SC_ARG_MAX }, { "CHILD_MAX", 0, _SC_CHILD_MAX }, { "CLK_TCK", 0, _SC_CLK_TCK }, { "NGROUPS_MAX", 0, _SC_NGROUPS_MAX },
        { "OPEN_MAX", 0, _SC_OPEN_MAX }, { "STREAM_MAX", 0, _SC_STREAM_MAX }, { "TZNAME_MAX", 0, _SC_TZNAME_MAX },
        { "_POSIX_VERSION", 0, _SC_VERSION }, { "PAGESIZE", 0, _SC_PAGESIZE }, { "PAGE_SIZE", 0, _SC_PAGESIZE },
        { "LINK_MAX", 1, _PC_LINK_MAX }, { "MAX_CANON", 1, _PC_MAX_CANON }, { "MAX_INPUT", 1, _PC_MAX_INPUT },
        { "NAME_MAX", 1, _PC_NAME_MAX }, { "PATH_MAX", 1, _PC_PATH_MAX }, { "PIPE_BUF", 1, _PC_PIPE_BUF },
        { "CHAR_BIT", 2, CHAR_BIT }, { "INT_MAX", 2, INT_MAX }, { "INT_MIN", 2, INT_MIN }, { "UINT_MAX", 2, UINT_MAX },
        { "LONG_MAX", 2, LONG_MAX }, { "LONG_MIN", 2, LONG_MIN }, { "SSIZE_MAX", 2, SSIZE_MAX }, { "LINE_MAX", 2, 2048 },
        { "BC_BASE_MAX", 2, 99 }, { "BC_DIM_MAX", 2, 2048 }, { "BC_SCALE_MAX", 2, 99 }, { "BC_STRING_MAX", 2, 1000 } };
    int n = sizeof t / sizeof *t, i = 1;
    if (i < ac && !strncmp(av[i], "-v", 2)) {       /* un seul environnement : la specification est seulement verifiee */
        const char *v = valeur(av[i] + 1, &i, ac, av);
        if (!v || strncmp(v, "POSIX_V", 7)) return usage("getconf [-v specification] variable [chemin]");
        i++;
    }
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i < ac && !strcmp(av[i], "-a")) {
        for (int k = 0; k < n; k++) printf("%s %ld\n", t[k].n, t[k].genre == 0 ? sysconf(t[k].v) : t[k].genre == 1 ? pathconf("/", t[k].v) : t[k].v);
        return 0;
    }
    if (i >= ac) return usage("getconf -a | getconf variable [chemin]");
    if (!strcmp(av[i], "PATH")) { puts("/bin"); return 0; }
    for (int k = 0; k < n; k++) if (!strcmp(av[i], t[k].n)) {
        if ((t[k].genre == 1) != (i + 1 < ac)) return usage(t[k].genre == 1 ? "getconf variable chemin" : "getconf variable");
        errno = 0;
        long v = t[k].genre == 0 ? sysconf(t[k].v) : t[k].genre == 1 ? pathconf(av[i + 1], t[k].v) : t[k].v;
        if (v == -1 && errno) { echec(av[i + 1 < ac ? i + 1 : i]); return 1; }
        if (v == -1 && t[k].genre != 2) puts("undefined"); else printf("%ld\n", v);
        return 0;
    }
    dprintf(2, "getconf: variable inconnue : %s\n", av[i]);
    return 1;
}
