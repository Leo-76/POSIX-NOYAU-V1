/* getopt_long : les options longues sont traitees ici, les courtes par getopt.
   Sauf avec "+", "-" ou POSIXLY_CORRECT, les arguments qui ne sont pas des
   options sont repousses apres elles dans av. */

/* echange les blocs voisins av[a..b) et av[b..c) en gardant l'ordre de chacun */
static void echange_blocs(char **av, int a, int b, int c)
{
    for (int i = b; i < c; i++, a++) {
        char *x = av[i];
        for (int j = i; j > a; j--) av[j] = av[j - 1];
        av[a] = x;
    }
}

/* av[optind] commence par "--" et n'est pas "--" */
static int option_longue(int ac, char *const av[], const char *courtes,
                         const struct option *longues, int *rang)
{
    const char *nom = av[optind++] + 2;
    size_t n = 0;
    while (nom[n] && nom[n] != '=') n++;
    int muet = courtes[0] == ':', trouve = -1, combien = 0;
    for (int i = 0; longues[i].name; i++) {
        if (strncmp(longues[i].name, nom, n)) continue;
        if (!longues[i].name[n]) { trouve = i; combien = 1; break; }   /* nom entier */
        trouve = i;
        combien++;
    }
    optopt = 0;
    if (combien != 1) {
        if (!muet && opterr)
            dprintf(2, "%s: option %s --%.*s\n", av[0], combien ? "ambigue" : "inconnue", (int)n, nom);
        return '?';
    }
    const struct option *o = &longues[trouve];
    if (nom[n] == '=') {
        if (o->has_arg == no_argument) {
            if (!muet && opterr) dprintf(2, "%s: l'option --%s ne prend pas d'argument\n", av[0], o->name);
            if (!o->flag) optopt = o->val;
            return '?';
        }
        optarg = (char *)nom + n + 1;
    } else if (o->has_arg == required_argument) {
        if (optind >= ac) {
            if (!muet && opterr) dprintf(2, "%s: l'option --%s demande un argument\n", av[0], o->name);
            if (!o->flag) optopt = o->val;
            return muet ? ':' : '?';
        }
        optarg = av[optind++];
    }
    if (rang) *rang = trouve;
    if (o->flag) { *o->flag = o->val; return 0; }
    return o->val;
}

int getopt_long(int ac, char *const av[], const char *courtes,
                const struct option *longues, int *rang)
{
    static int sautes;                       /* arguments ordinaires juste avant optind */
    static int attendu;                      /* optind laisse au dernier appel */
    char mode = *courtes == '+' || *courtes == '-' ? *courtes++ : 0;
    if (getenv("POSIXLY_CORRECT")) mode = '+';
    if (optind == 0 || optind != attendu) sautes = 0;
    if (optind == 0) optind = 1;
    optarg = NULL;
    if (!sautes) {
        int i = optind;
        while (i < ac && (av[i][0] != '-' || !av[i][1])) i++;
        if (i > optind) {
            if (mode == '-') { optarg = av[optind++]; attendu = optind; return 1; }
            if (mode == '+' || i >= ac) { attendu = optind; return -1; }
            sautes = i - optind;
            optind = i;
        }
    }
    int avant = optind, r;
    if (optind < ac && av[optind][0] == '-' && av[optind][1] == '-' && av[optind][2])
        r = option_longue(ac, av, courtes, longues, rang);
    else
        r = getopt(ac, av, courtes);
    if (sautes && optind > avant) {          /* l'option est finie : elle passe devant */
        echange_blocs((char **)av, avant - sautes, avant, optind);
        optind -= sautes;
        sautes = 0;
    }
    attendu = optind;
    return r;
}
