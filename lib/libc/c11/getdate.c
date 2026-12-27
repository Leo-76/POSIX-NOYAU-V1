int getdate_err;
struct tm *getdate(const char *texte)
{
    static struct tm r;
    const char *modeles = getenv("DATEMSK");
    if (!modeles || !*modeles) { getdate_err = 1; return NULL; }
    FILE *f = fopen(modeles, "r");
    if (!f) { getdate_err = 2; return NULL; }
    char l[256];
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0;
        time_t ici = time(NULL);
        struct tm base = *localtime(&ici), t = base;
        t.tm_year = t.tm_mon = t.tm_mday = t.tm_wday = -1000000;
        t.tm_hour = t.tm_min = t.tm_sec = 0;
        const char *fin = strptime(texte, l, &t);
        if (!fin || *fin) continue;
        fclose(f);
        /* les parties absentes viennent de la date du jour */
        int jour = t.tm_wday;
        if (t.tm_year == -1000000) t.tm_year = base.tm_year;
        if (t.tm_mon == -1000000) t.tm_mon = base.tm_mon;
        if (t.tm_mday == -1000000) t.tm_mday = jour >= 0 ? base.tm_mday + (jour - base.tm_wday + 7) % 7 : base.tm_mday;
        t.tm_isdst = 0;
        struct tm voulu = t;
        if (mktime(&t) == (time_t)-1 || (voulu.tm_mday >= 1 && voulu.tm_mday <= 31 && jour < 0 && t.tm_mday != voulu.tm_mday)) { getdate_err = 8; return NULL; }
        r = t;
        return &r;
    }
    fclose(f);
    getdate_err = 7;
    return NULL;
}
