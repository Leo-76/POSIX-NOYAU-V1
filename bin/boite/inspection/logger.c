/* logger [-i] [-f fichier] [-p [categorie.]niveau] [-t etiquette] [message...] */
static int priorite_de(const char *t)
{
    static const char *niveaux[] = { "emerg", "alert", "crit", "err", "warning", "notice", "info", "debug" };
    static const struct { const char *n; int v; } cat[] = { { "kern", LOG_KERN }, { "user", LOG_USER },
        { "local0", LOG_LOCAL0 }, { "local1", LOG_LOCAL1 }, { "local2", LOG_LOCAL2 }, { "local3", LOG_LOCAL3 },
        { "local4", LOG_LOCAL4 }, { "local5", LOG_LOCAL5 }, { "local6", LOG_LOCAL6 }, { "local7", LOG_LOCAL7 } };
    int c = LOG_USER, n = -1;
    const char *p = strchr(t, '.');
    if (p) {
        int k = 0, nb = sizeof cat / sizeof *cat;
        while (k < nb && (strlen(cat[k].n) != (size_t)(p - t) || strncmp(t, cat[k].n, p - t))) k++;
        if (k == nb) return -1;
        c = cat[k].v; t = p + 1;
    }
    for (int k = 0; k < 8; k++) if (!strcmp(t, niveaux[k])) n = k;
    return n < 0 ? -1 : c | n;
}
static int fait_logger(int ac, char **av)
{
    static const char *u = "logger [-i] [-f fichier] [-p priorite] [-t etiquette] [message...]";
    int i = 1, options = 0, pri = LOG_USER | LOG_NOTICE;
    const char *fichier = NULL, *etiquette = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'i') { options |= LOG_PID; continue; }
            char l = *o, *v;
            if (!strchr("fpt", l) || !(v = valeur(o, &i, ac, av))) return usage(u);
            if (l == 'f') fichier = v; else if (l == 't') etiquette = v;
            else if ((pri = priorite_de(v)) < 0) { dprintf(2, "logger: priorite inconnue : %s\n", v); return 2; }
            break;
        }
    }
    if (!etiquette) { struct passwd *p = getpwuid(getuid()); etiquette = p ? p->pw_name : "logger"; }
    openlog(etiquette, options, LOG_USER);
    char m[400]; size_t n = 0; m[0] = 0;
    if (i < ac) {
        for (; i < ac && n < sizeof m - 1; i++) n += snprintf(m + n, sizeof m - n, "%s%s", n ? " " : "", av[i]);
        syslog(pri, "%s", m);
        return 0;
    }
    FILE *f = ouvre(fichier);                   /* sans message : une entree par ligne */
    if (!f) return 1;
    char *l = NULL; size_t cap = 0;
    while (ligne_de(f, &l, &cap)) syslog(pri, "%s", l);
    ferme(f);
    return erreur;
}
