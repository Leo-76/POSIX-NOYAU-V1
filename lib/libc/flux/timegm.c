/* comme mktime, mais la date est en temps universel */
time_t timegm(struct tm *r)
{
    long a = r->tm_year + 1900L + r->tm_mon / 12; int m = r->tm_mon % 12;
    if (m < 0) m += 12, a--;
    long t = jours_depuis_1970(a, m + 1, r->tm_mday) * 86400 + r->tm_hour * 3600L + r->tm_min * 60L + r->tm_sec;
    eclate(t, r);
    return t;
}
