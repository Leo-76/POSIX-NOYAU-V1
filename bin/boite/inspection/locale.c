static int fait_locale(int ac, char **av)
{
    static const char *cat[] = { "LC_CTYPE", "LC_NUMERIC", "LC_TIME", "LC_COLLATE", "LC_MONETARY", "LC_MESSAGES" };
    /* les mots-cles de la locale POSIX */
    static const struct { const char *cat, *nom, *val; int nombre; } mots[] = {
        { "LC_NUMERIC", "decimal_point", ".", 0 }, { "LC_NUMERIC", "thousands_sep", "", 0 }, { "LC_NUMERIC", "grouping", "-1", 1 },
        { "LC_TIME", "abday", "Sun;Mon;Tue;Wed;Thu;Fri;Sat", 0 }, { "LC_TIME", "day", "Sunday;Monday;Tuesday;Wednesday;Thursday;Friday;Saturday", 0 },
        { "LC_TIME", "abmon", "Jan;Feb;Mar;Apr;May;Jun;Jul;Aug;Sep;Oct;Nov;Dec", 0 },
        { "LC_TIME", "mon", "January;February;March;April;May;June;July;August;September;October;November;December", 0 },
        { "LC_TIME", "d_t_fmt", "%a %b %e %H:%M:%S %Y", 0 }, { "LC_TIME", "d_fmt", "%m/%d/%y", 0 }, { "LC_TIME", "t_fmt", "%H:%M:%S", 0 },
        { "LC_TIME", "am_pm", "AM;PM", 0 }, { "LC_MESSAGES", "yesexpr", "^[yY]", 0 }, { "LC_MESSAGES", "noexpr", "^[nN]", 0 } };
    int c_ = 0, k_ = 0, debut = 1;
    for (; debut < ac && (!strcmp(av[debut], "-c") || !strcmp(av[debut], "-k") || !strcmp(av[debut], "-ck") || !strcmp(av[debut], "-kc")); debut++) {
        if (strchr(av[debut], 'c')) c_ = 1;
        if (strchr(av[debut], 'k')) k_ = 1;
    }
    if (debut < ac && av[debut][0] != '-') {
        int r = 0;
        for (int i = debut; i < ac; i++) {
            if (!strcmp(av[i], "charmap")) { if (c_) puts("LC_CTYPE"); printf(k_ ? "charmap=\"%s\"\n" : "%s\n", nl_langinfo(CODESET)); continue; }
            int vu = 0;
            for (size_t n = 0; n < sizeof mots / sizeof *mots; n++) {
                if (strcmp(av[i], mots[n].nom) && strcmp(av[i], mots[n].cat)) continue;
                if (c_ && (!vu || strcmp(av[i], mots[n].cat))) puts(mots[n].cat);
                vu = 1;
                if (k_) printf(mots[n].nombre ? "%s=%s\n" : "%s=\"%s\"\n", mots[n].nom, mots[n].val); else puts(mots[n].val);
            }
            if (!vu) { dprintf(2, "locale: nom non pris en charge : %s\n", av[i]); r = 1; }
        }
        return r;
    }
    if (ac == 1) {
        const char *tout = getenv("LC_ALL"), *lang = getenv("LANG");
        printf("LANG=%s\n", lang ? lang : "");
        for (int k = 0; k < 6; k++) printf("%s=\"C\"\n", cat[k]);
        printf("LC_ALL=%s\n", tout ? tout : "");
    } else if (!strcmp(av[1], "-a")) puts("C\nPOSIX");
    else if (!strcmp(av[1], "-m")) puts(nl_langinfo(CODESET));
    else return usage("locale [-a|-m] | locale [-ck] nom...");
    return 0;
}
