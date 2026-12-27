static int fait_date(int ac, char **av)
{
    time_t t = time(0); char b[256]; int u = ac > 1 && !strcmp(av[1], "-u"), i = 1 + u;
    struct tm *m = u ? gmtime(&t) : localtime(&t);
    const char *f = i < ac && av[i][0] == '+' ? av[i] + 1 : "%a %b %d %H:%M:%S %Z %Y";
    b[0] = 0;
    if (!strftime(b, sizeof b, f, m) && *f) return 1;
    puts(b);
    return 0;
}
