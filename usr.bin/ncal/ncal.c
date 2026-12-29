/* ncal [-w] [[mois] annee] : un mois en colonnes (les semaines), -w avec leurs numeros ISO.
   ncal -e [annee] : la date de Paques. */
#include <libc.h>
#include <time.h>
#include <calendar.h>

int main(int ac, char **av)
{
    int c, semaines = 0, paques = 0;
    while ((c = getopt(ac, av, "we")) != -1) {
        if (c == 'w') semaines = 1;
        else if (c == 'e') paques = 1;
        else goto usage;
    }
    time_t t = time(NULL);
    struct tm *h = localtime(&t);
    int an = h->tm_year + 1900, mois = h->tm_mon + 1, n = ac - optind;
    if (n > 2 || (paques && n > 1)) goto usage;
    if (n) an = atoi(av[ac - 1]);
    if (n == 2) mois = atoi(av[optind]);
    if (an < 1 || an > 9999 || mois < 1 || mois > 12) goto usage;
    int a, m, j;
    if (paques) {
        cal_date(cal_paques(an), &a, &m, &j);
        printf("%02d/%02d/%04d\n", j, m, a);
        return 0;
    }
    static const char *const noms[] = { "janvier", "fevrier", "mars", "avril", "mai", "juin", "juillet", "aout",
        "septembre", "octobre", "novembre", "decembre" };
    static const char *const jours[] = { "lu", "ma", "me", "je", "ve", "sa", "di" };
    long premier = cal_jour(an, mois, 1), lundi = premier - cal_semaine(premier);
    int nb = (int)((premier + cal_longueur(an, mois) - lundi + 6) / 7);
    printf("    %s %d\n", noms[mois - 1], an);
    for (int d = 0; d < 7; d++) {
        printf("%s", jours[d]);
        for (int s = 0; s < nb; s++) {
            long x = lundi + 7 * s + d - premier;
            if (x < 0 || x >= cal_longueur(an, mois)) printf("   ");
            else printf(" %2ld", x + 1);
        }
        putchar('\n');
    }
    if (semaines) {
        printf("  ");
        for (int s = 0; s < nb; s++) printf(" %2d", cal_semaine_iso(lundi + 7 * s));
        putchar('\n');
    }
    return 0;
usage:
    dprintf(2, "usage: ncal [-w] [[mois] annee] | ncal -e [annee]\n");
    return 2;
}
