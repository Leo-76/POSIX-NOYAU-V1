/* ---------- gettext et ngettext ---------- */
/* sequences d'echappement de l'option -e */
static void deplie(const char *s, char *d)
{
    while (*s) {
        if (*s != '\\' || !s[1]) { *d++ = *s++; continue; }
        const char *k = strchr("abfnrtv\\", *++s);
        if (k && *k) { *d++ = "\a\b\f\n\r\t\v\\"[k - "abfnrtv\\"]; s++; }
        else if (*s >= '0' && *s <= '7') { int v = 0; for (int n = 0; n < 3 && *s >= '0' && *s <= '7'; n++) v = v * 8 + *s++ - '0'; *d++ = v; }
        else *d++ = '\\';
    }
    *d = 0;
}
static int fait_gettext(int ac, char **av, int pluriel)
{
    const char *u = pluriel ? "ngettext [-e|-E] [-d domaine] [domaine] msgid msgid_pluriel n" : "gettext [-eEns] [-d domaine] [domaine] msgid...";
    int i = 1, ech = 0, s = 0, nu = 0; const char *dom = getenv("TEXTDOMAIN");
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'e') ech = 1; else if (*o == 'E') ech = 0; else if (*o == 'n' && !pluriel) nu = 1; else if (*o == 's' && !pluriel) s = 1;
            else if (*o == 'd') { if (!(dom = valeur(o, &i, ac, av))) return usage(u); break; }
            else return usage(u);
        }
    }
    int reste = ac - i, sans = pluriel ? 3 : 1;
    if (!s && reste == sans + 1) dom = av[i++];
    else if (s ? reste < 1 : reste != sans) return usage(u);
    const char *dossier = getenv("TEXTDOMAINDIR");
    if (dom && *dom) { textdomain(dom); if (dossier && *dossier) bindtextdomain(dom, dossier); }
    static char t[3][4096];
    for (int k = 0; k < ac - i && k < (s ? ac : 2); k++) {
        const char *m = av[i + k];
        if (strlen(m) >= sizeof t[0]) { dprintf(2, "%s: message trop long\n", av[0]); return 1; }
        if (ech) deplie(m, t[k < 2 ? k : 0]);
        if (!s) continue;
        const char *x = ech ? t[k < 2 ? k : 0] : m;
        printf("%s%s", k ? " " : "", dom && *dom ? gettext(x) : x);
    }
    if (s) { if (!nu) putchar('\n'); return 0; }
    const char *a = ech ? t[0] : av[i];
    if (pluriel) {
        char *f; unsigned long n = strtoul(av[i + 2], &f, 10);
        if (!*av[i + 2] || *f) return usage(u);
        const char *b = ech ? t[1] : av[i + 1];
        fputs(dom && *dom ? ngettext(a, b, n) : n == 1 ? a : b, stdout);
    } else fputs(dom && *dom ? gettext(a) : a, stdout);
    return 0;
}
