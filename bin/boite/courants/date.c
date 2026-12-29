static time_t instant(struct tm *, int);       /* base/touch.c */
/* date [-u] [+format] ; date [-u] mmjjhhmm[[cc]aa] regle l'horloge (root) */
static int date_regle(const char *t, int utc)
{
    size_t n = strlen(t);
    time_t maintenant = time(0);
    struct tm d = utc ? *gmtime(&maintenant) : *localtime(&maintenant);
    if ((n != 8 && n != 10 && n != 12) || strspn(t, "0123456789") != n) { dprintf(2, "usage: date [-u] [+format | mmjjhhmm[[cc]aa]]\n"); return 2; }
    int v[6];
    for (size_t k = 0; k < n / 2; k++) v[k] = (t[2 * k] - '0') * 10 + t[2 * k + 1] - '0';
    d.tm_mon = v[0] - 1; d.tm_mday = v[1]; d.tm_hour = v[2]; d.tm_min = v[3]; d.tm_sec = 0;
    if (n == 10) d.tm_year = v[4] < 69 ? v[4] + 100 : v[4];
    else if (n == 12) d.tm_year = v[4] * 100 + v[5] - 1900;
    if (d.tm_mon < 0 || d.tm_mon > 11 || d.tm_mday < 1 || d.tm_mday > 31 || d.tm_hour > 23 || d.tm_min > 59) { dprintf(2, "date: date incorrecte\n"); return 1; }
    struct timespec s = { instant(&d, utc), 0 };
    if (clock_settime(CLOCK_REALTIME, &s)) { echec("date"); return 1; }
    return 0;
}
static int fait_date(int ac, char **av)
{
    int u = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (strcmp(av[i], "-u")) { dprintf(2, "usage: date [-u] [+format | mmjjhhmm[[cc]aa]]\n"); return 2; }
        u = 1;
    }
    if (i < ac && av[i][0] != '+') return date_regle(av[i], u);
    time_t t = time(0); char b[256];
    struct tm *m = u ? gmtime(&t) : localtime(&t);
    const char *f = i < ac ? av[i] + 1 : "%a %b %e %H:%M:%S %Z %Y";
    b[0] = 0;
    if (!strftime(b, sizeof b, f, m) && *f) return 1;
    puts(b);
    return 0;
}
