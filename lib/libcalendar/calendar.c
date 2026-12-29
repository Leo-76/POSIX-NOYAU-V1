/* calculs de calendrier gregorien (proleptique avant 1582) */
#include <calendar.h>

int cal_bissextile(int a) { return !(a % 4) && (a % 100 || !(a % 400)); }

int cal_longueur(int a, int m)
{
    static const int l[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return m < 1 || m > 12 ? 0 : l[m - 1] + (m == 2 && cal_bissextile(a));
}

static long avant(int a) { long p = a - 1; return 365 * p + p / 4 - p / 100 + p / 400; }

long cal_jour(int a, int m, int j)
{
    long n = avant(a);
    for (int i = 1; i < m; i++) n += cal_longueur(a, i);
    return n + j - 1;
}

void cal_date(long n, int *a, int *m, int *j)
{
    int an = (int)(n / 366) + 1, mois = 1;
    while (avant(an + 1) <= n) an++;
    n -= avant(an);
    while (n >= cal_longueur(an, mois)) n -= cal_longueur(an, mois++);
    *a = an;
    *m = mois;
    *j = (int)n + 1;
}

int cal_semaine(long n) { return (int)(n % 7); }        /* le 1er janvier de l'an 1 est un lundi */

/* la semaine d'un jour est celle de son jeudi */
int cal_semaine_iso(long n)
{
    long jeudi = n - cal_semaine(n) + 3;
    int a, m, j;
    cal_date(jeudi, &a, &m, &j);
    return (int)((jeudi - avant(a)) / 7) + 1;
}

/* algorithme de Meeus, Jones et Butcher */
long cal_paques(int an)
{
    int a = an % 19, b = an / 100, c = an % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451, n = h + l - 7 * m + 114;
    return cal_jour(an, n / 31, n % 31 + 1);
}
