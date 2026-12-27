static int fait_locale(int ac, char **av)
{
    static const char *cat[] = { "LC_CTYPE", "LC_NUMERIC", "LC_TIME", "LC_COLLATE", "LC_MONETARY", "LC_MESSAGES" };
    if (ac == 1) {
        const char *tout = getenv("LC_ALL"), *lang = getenv("LANG");
        printf("LANG=%s\n", lang ? lang : "");
        for (int k = 0; k < 6; k++) printf("%s=\"C\"\n", cat[k]);
        printf("LC_ALL=%s\n", tout ? tout : "");
    } else if (!strcmp(av[1], "-a")) puts("C\nPOSIX");
    else if (!strcmp(av[1], "-m")) puts(nl_langinfo(CODESET));
    else for (int i = 1; i < ac; i++) {
        if (!strcmp(av[i], "charmap")) puts(nl_langinfo(CODESET));
        else { dprintf(2, "locale: nom non pris en charge : %s\n", av[i]); return 1; }
    }
    return 0;
}
