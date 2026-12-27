static const char *jours[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char *mois[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
static long jours_depuis_1970(long a, int m, long j)          /* m de 1 a 12 */
{
    a -= m <= 2;
    long ere = (a >= 0 ? a : a - 399) / 400, ae = a - ere * 400;
    long ja = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + j - 1;
    return ere * 146097 + ae * 365 + ae / 4 - ae / 100 + ja - 719468;
}
static void eclate(long t, struct tm *r)
{
    long j = t / 86400, s = t % 86400;
    if (s < 0) s += 86400, j--;
    r->tm_hour = s / 3600; r->tm_min = s / 60 % 60; r->tm_sec = s % 60;
    r->tm_wday = (int)(((j + 4) % 7 + 7) % 7);
    long z = j + 719468, ere = (z >= 0 ? z : z - 146096) / 146097, je = z - ere * 146097;
    long ae = (je - je / 1460 + je / 36524 - je / 146096) / 365, ja = je - (365 * ae + ae / 4 - ae / 100), mp = (5 * ja + 2) / 153;
    int m = mp + (mp < 10 ? 3 : -9);
    long a = ae + ere * 400 + (m <= 2);
    r->tm_mday = ja - (153 * mp + 2) / 5 + 1; r->tm_mon = m - 1; r->tm_year = a - 1900;
    r->tm_yday = j - jours_depuis_1970(a, 1, 1); r->tm_isdst = 0;
}
static struct tm tm_commun;
struct tm *gmtime(const time_t *t) { eclate(*t, &tm_commun); return &tm_commun; }
