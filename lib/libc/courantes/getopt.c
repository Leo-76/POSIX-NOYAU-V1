char *optarg;
int optind = 1, opterr = 1, optopt;
int getopt(int ac, char *const av[], const char *opts)
{
    static int dans;                        /* position dans un groupe comme -abc */
    static int suivant;
    if (optind == 0) optind = 1, dans = 0;
    if (optind != suivant) dans = 0;        /* optind a ete reecrit : on repart */
    optarg = NULL;
    if (!dans) {
        const char *a = optind < ac ? av[optind] : NULL;
        if (!a || a[0] != '-' || !a[1]) return -1;
        if (a[1] == '-' && !a[2]) { optind++; return -1; }
        dans = 1;
    }
    int c = (unsigned char)av[optind][dans++];
    const char *p = c == ':' ? NULL : strchr(opts, c);
    int fini = !av[optind][dans], muet = opts[0] == ':' || (opts[0] == '+' && opts[1] == ':');
    if (p && p[1] == ':') {
        if (!fini) optarg = av[optind] + dans;
        else if (optind + 1 < ac) optarg = av[++optind];
        else {
            optind++; dans = 0; suivant = optind; optopt = c;
            if (!muet && opterr) dprintf(2, "%s: l'option -%c demande un argument\n", av[0], c);
            return muet ? ':' : '?';
        }
        fini = 1;
    }
    if (fini) optind++, dans = 0;
    suivant = optind;
    if (!p) {
        optopt = c;
        if (!muet && opterr) dprintf(2, "%s: option inconnue -%c\n", av[0], c);
        return '?';
    }
    return c;
}
