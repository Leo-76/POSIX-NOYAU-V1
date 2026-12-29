/* locale [-a|-m] ; locale [-ck] nom... : valeurs de la locale en cours */
static const char *const loc_cats[] = { "LC_CTYPE", "LC_NUMERIC", "LC_TIME", "LC_COLLATE", "LC_MONETARY", "LC_MESSAGES" };
static const int loc_nums[] = { LC_CTYPE, LC_NUMERIC, LC_TIME, LC_COLLATE, LC_MONETARY, LC_MESSAGES };
static const struct loc_mot_cle { const char *cat, *nom; nl_item de; int n, genre; } loc_mots[] = {    /* genre : 0 texte, 1 nombre */
    { "LC_CTYPE", "charmap", CODESET, 1, 0 },
    { "LC_NUMERIC", "decimal_point", RADIXCHAR, 1, 0 }, { "LC_NUMERIC", "thousands_sep", THOUSEP, 1, 0 }, { "LC_NUMERIC", "grouping", -1, 1, 1 },
    { "LC_TIME", "abday", ABDAY_1, 7, 0 }, { "LC_TIME", "day", DAY_1, 7, 0 }, { "LC_TIME", "abmon", ABMON_1, 12, 0 },
    { "LC_TIME", "mon", MON_1, 12, 0 }, { "LC_TIME", "d_t_fmt", D_T_FMT, 1, 0 }, { "LC_TIME", "d_fmt", D_FMT, 1, 0 },
    { "LC_TIME", "t_fmt", T_FMT, 1, 0 }, { "LC_TIME", "am_pm", AM_STR, 2, 0 }, { "LC_TIME", "t_fmt_ampm", T_FMT_AMPM, 1, 0 },
    { "LC_MONETARY", "int_curr_symbol", -1, 1, 0 }, { "LC_MONETARY", "currency_symbol", -1, 1, 0 },
    { "LC_MONETARY", "mon_decimal_point", -1, 1, 0 }, { "LC_MONETARY", "mon_thousands_sep", -1, 1, 0 },
    { "LC_MONETARY", "positive_sign", -1, 1, 0 }, { "LC_MONETARY", "negative_sign", -1, 1, 0 }, { "LC_MONETARY", "frac_digits", -1, 1, 1 },
    { "LC_MESSAGES", "yesexpr", YESEXPR, 1, 0 }, { "LC_MESSAGES", "noexpr", NOEXPR, 1, 0 } };
static void loc_valeur(const struct loc_mot_cle *m, int cle)
{
    char t[1024] = "";
    size_t n = 0;
    if (cle) printf(m->genre ? "%s=" : "%s=\"", m->nom);
    if (m->de >= 0)
        for (int i = 0; i < m->n; i++) n += snprintf(t + n, sizeof t - n, "%s%s", i ? ";" : "", nl_langinfo(m->de + i));
    else {
        struct lconv *l = localeconv();
        const char *s = !strcmp(m->nom, "int_curr_symbol") ? l->int_curr_symbol : !strcmp(m->nom, "currency_symbol") ? l->currency_symbol :
            !strcmp(m->nom, "mon_decimal_point") ? l->mon_decimal_point : !strcmp(m->nom, "mon_thousands_sep") ? l->mon_thousands_sep :
            !strcmp(m->nom, "positive_sign") ? l->positive_sign : !strcmp(m->nom, "negative_sign") ? l->negative_sign : NULL;
        if (s) snprintf(t, sizeof t, "%s", s);
        else if (!strcmp(m->nom, "frac_digits")) snprintf(t, sizeof t, "%d", l->frac_digits == 127 ? -1 : l->frac_digits);
        else if (!*l->grouping) strcpy(t, "-1");
        else for (const char *g = l->grouping; *g; g++) n += snprintf(t + n, sizeof t - n, "%s%d", n ? ";" : "", *g == 127 ? -1 : *g);
    }
    printf(cle && !m->genre ? "%s\"\n" : "%s\n", t);
}
static int fait_locale(int ac, char **av)
{
    int c_ = 0, k_ = 0, debut = 1;
    for (; debut < ac && (!strcmp(av[debut], "-c") || !strcmp(av[debut], "-k") || !strcmp(av[debut], "-ck") || !strcmp(av[debut], "-kc")); debut++) {
        if (strchr(av[debut], 'c')) c_ = 1;
        if (strchr(av[debut], 'k')) k_ = 1;
    }
    if (debut < ac && av[debut][0] != '-') {
        int r = 0;
        for (int i = debut; i < ac; i++) {
            int vu = 0;
            for (size_t n = 0; n < sizeof loc_mots / sizeof *loc_mots; n++) {
                const struct loc_mot_cle *m = &loc_mots[n];
                if (strcmp(av[i], m->nom) && strcmp(av[i], m->cat)) continue;
                if (c_ && (!vu || strcmp(av[i], m->cat))) puts(m->cat);
                vu = 1;
                loc_valeur(m, k_);
            }
            if (!vu) { dprintf(2, "locale: nom non pris en charge : %s\n", av[i]); r = 1; }
        }
        return r;
    }
    if (ac == 1) {
        const char *tout = getenv("LC_ALL"), *lang = getenv("LANG");
        printf("LANG=%s\n", lang ? lang : "");
        for (int k = 0; k < 6; k++) {
            const char *v = getenv(loc_cats[k]);
            if (v && *v && !(tout && *tout)) printf("%s=%s\n", loc_cats[k], v);
            else printf("%s=\"%s\"\n", loc_cats[k], setlocale(loc_nums[k], NULL));
        }
        printf("LC_ALL=%s\n", tout ? tout : "");
    } else if (!strcmp(av[1], "-a")) {
        puts("C\nPOSIX");
        DIR *d = opendir("/usr/share/locale");
        for (struct dirent *e; d && (e = readdir(d));) {
            char p[PATH_MAX];
            snprintf(p, sizeof p, "/usr/share/locale/%s/locale", e->d_name);
            if (e->d_name[0] != '.' && !access(p, R_OK)) puts(e->d_name);
        }
        if (d) closedir(d);
    } else if (!strcmp(av[1], "-m")) puts("ANSI_X3.4-1968\nUTF-8");
    else return usage("locale [-a|-m] | locale [-ck] nom...");
    return 0;
}
