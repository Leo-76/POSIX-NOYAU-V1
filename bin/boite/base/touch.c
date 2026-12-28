/* touch [-acm] [-r reference | -t [[SS]AA]MMJJhhmm[.ss] | -d AAAA-MM-JJThh:mm:ss[.f][Z]] fichier... */
static int chiffres(const char **t, int n)
{
    int v = 0;
    for (; n--; (*t)++) { if (!isdigit((unsigned char)**t)) return -1; v = 10 * v + **t - '0'; }
    return v;
}
static time_t instant(struct tm *d, int utc)
{
    if (!utc) { d->tm_isdst = -1; return mktime(d); }
    long a = d->tm_year + 1900, mois = d->tm_mon + 1;
    if (mois <= 2) a--, mois += 12;
    long jours = 365 * a + a / 4 - a / 100 + a / 400 + (153 * (mois - 3) + 2) / 5 + d->tm_mday - 1 - 719468;
    return jours * 86400 + d->tm_hour * 3600 + d->tm_min * 60 + d->tm_sec;
}
static int date_t(const char *t, time_t *v)
{
    const char *point = strchr(t, '.');
    int n = point ? point - t : (int)strlen(t), a, s = 0;
    time_t maintenant = time(NULL);
    struct tm d = *localtime(&maintenant);
    if (n == 12) { if ((a = chiffres(&t, 4)) < 0) return -1; d.tm_year = a - 1900; }
    else if (n == 10) { if ((a = chiffres(&t, 2)) < 0) return -1; d.tm_year = a < 69 ? a + 100 : a; }
    else if (n != 8) return -1;
    d.tm_mon = chiffres(&t, 2) - 1; d.tm_mday = chiffres(&t, 2); d.tm_hour = chiffres(&t, 2); d.tm_min = chiffres(&t, 2);
    if (*t == '.') { t++; s = chiffres(&t, 2); }
    if (*t || d.tm_mon < 0 || d.tm_mon > 11 || d.tm_mday < 1 || d.tm_mday > 31 || d.tm_hour < 0 || d.tm_hour > 23
        || d.tm_min < 0 || d.tm_min > 59 || s < 0 || s > 60) return -1;
    d.tm_sec = s;
    *v = instant(&d, 0);
    return 0;
}
static int date_d(const char *t, time_t *v)
{
    struct tm d = { 0 };
    int utc = 0;
    d.tm_year = chiffres(&t, 4) - 1900; if (*t++ != '-') return -1;
    d.tm_mon = chiffres(&t, 2) - 1;     if (*t++ != '-') return -1;
    d.tm_mday = chiffres(&t, 2);        if (*t != 'T' && *t != ' ') return -1;
    t++;
    d.tm_hour = chiffres(&t, 2);        if (*t++ != ':') return -1;
    d.tm_min = chiffres(&t, 2);         if (*t++ != ':') return -1;
    d.tm_sec = chiffres(&t, 2);
    if (*t == '.' || *t == ',') { t++; while (isdigit((unsigned char)*t)) t++; }
    if (*t == 'Z') utc = 1, t++;
    if (*t || d.tm_year < 0 || d.tm_mon < 0 || d.tm_mon > 11 || d.tm_mday < 1 || d.tm_mday > 31
        || d.tm_hour < 0 || d.tm_hour > 23 || d.tm_min < 0 || d.tm_min > 59 || d.tm_sec < 0 || d.tm_sec > 60) return -1;
    *v = instant(&d, utc);
    return 0;
}
static int fait_touch(int ac, char **av)
{
    static const char *u = "touch [-acm] [-r fichier | -t date | -d date] fichier...";
    int i = 1, acces = 0, modif = 0, sans_creer = 0, fixe = 0;
    time_t a = time(NULL), m = a;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'a') acces = 1;
            else if (*o == 'm') modif = 1;
            else if (*o == 'c') sans_creer = 1;
            else if (*o == 'r' || *o == 't' || *o == 'd') {
                char l = *o, *v = valeur(o, &i, ac, av);
                struct stat s;
                if (!v) return usage(u);
                if (l == 'r') { if (stat(v, &s)) { echec(v); return 1; } a = s.st_atime; m = s.st_mtime; }
                else { if ((l == 't' ? date_t : date_d)(v, &a)) return usage(u); m = a; }
                fixe = 1;
                break;
            } else return usage(u);
        }
    }
    if (i >= ac) return usage(u);
    if (!acces && !modif) acces = modif = 1;
    for (; i < ac; i++) {
        struct stat s;
        if (stat(av[i], &s)) {
            if (errno != ENOENT) { echec(av[i]); continue; }
            if (sans_creer) continue;
            int f = open(av[i], O_WRONLY | O_CREAT, 0666);
            if (f < 0) { echec(av[i]); continue; }
            close(f);
            if (stat(av[i], &s)) { echec(av[i]); continue; }
        }
        if (acces && modif && !fixe) { if (utime(av[i], 0)) echec(av[i]); continue; }
        struct timespec t[2] = { { acces ? a : s.st_atime, 0 }, { modif ? m : s.st_mtime, 0 } };
        if (utimensat(AT_FDCWD, av[i], t, 0)) echec(av[i]);
    }
    return erreur;
}
