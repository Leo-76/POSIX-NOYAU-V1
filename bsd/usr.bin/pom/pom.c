/* pom [-p] [aaaa-mm-jj [hh:mm]] : phase de la Lune (heure UTC). Termes principaux de la methode des
   « Astronomical Algorithms » de J. Meeus : quelques dixiemes de pour cent d'erreur. */
#include "libc.h"
#include <math.h>

#define DEG (3.14159265358979323846 / 180)

/* fraction eclairee, 0 a 1 ; *croit : entre la nouvelle et la pleine Lune */
static double eclaire(time_t t, int *croit)
{
    double s = (t / 86400.0 + 2440587.5 - 2451545.0) / 36525;     /* siecles depuis l'an 2000 */
    double d = 297.8501921 + 445267.1114034 * s;                  /* elongation moyenne */
    double m = 357.5291092 + 35999.0502909 * s;                   /* anomalie du Soleil */
    double l = 134.9633964 + 477198.8675055 * s;                  /* anomalie de la Lune */
    double corr = 6.289 * sin(l * DEG) - 2.100 * sin(m * DEG) + 1.274 * sin((2 * d - l) * DEG)
                + 0.658 * sin(2 * d * DEG) + 0.214 * sin(2 * l * DEG) + 0.110 * sin(d * DEG);
    double elongation = fmod(d + corr, 360);
    if (elongation < 0) elongation += 360;
    *croit = elongation < 180;
    return (1 - cos(elongation * DEG)) / 2;
}

int main(int ac, char **av)
{
    int seul = ac > 1 && !strcmp(av[1], "-p"), i = 1 + seul;
    time_t t = time(NULL);
    if (ac - i > 2) goto usage;
    if (i < ac) {
        struct tm d = { .tm_hour = 12 };
        char *f = strptime(av[i], "%Y-%m-%d", &d);
        if (!f || *f) goto usage;
        if (i + 1 < ac && (!(f = strptime(av[i + 1], "%H:%M", &d)) || *f)) goto usage;
        t = timegm(&d);
    }
    int croit;
    double e = eclaire(t, &croit);
    int pc = (int)(e * 100 + 0.5);
    if (seul) { printf("%d\n", pc); return 0; }
    char date[32];
    strftime(date, sizeof date, "%Y-%m-%d %H:%M", gmtime(&t));
    const char *nom = pc <= 1 ? "nouvelle Lune" : pc >= 99 ? "pleine Lune"
        : pc >= 48 && pc <= 52 ? (croit ? "premier quartier" : "dernier quartier")
        : pc < 50 ? (croit ? "premier croissant" : "dernier croissant")
        : (croit ? "gibbeuse croissante" : "gibbeuse decroissante");
    printf("%s UTC : %s, eclairee a %d %%\n", date, nom, pc);
    return 0;
usage:
    dprintf(2, "usage: pom [-p] [aaaa-mm-jj [hh:mm]]\n");
    return 1;
}
