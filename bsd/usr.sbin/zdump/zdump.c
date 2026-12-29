/* zdump [-t secondes] zone|TZ... : l'heure dans chaque zone de /usr/share/zoneinfo/zones.tab (ou pour
   une valeur de TZ). La bibliotheque ignore l'heure d'ete : pas de liste des changements d'heure. */
#include "libc.h"

#define TABLE "/usr/share/zoneinfo/zones.tab"

/* TZ d'une zone ; 0 trouvee, 1 inconnue, 2 decalage non entier */
static int cherche(const char *zone, char *tz, size_t n, int *ete)
{
    FILE *f = fopen(TABLE, "r");
    if (!f) return 1;
    char l[160];
    int r = 1;
    size_t k = strlen(zone);
    while (r == 1 && fgets(l, sizeof l, f)) {
        if (*l == '#' || strncmp(l, zone, k) || l[k] != ' ') continue;
        char *v = l + k + 1, *fin = strchr(v, ' ');
        if (!fin) continue;
        *fin = 0;
        *ete = fin[1] == 'o';
        r = strcmp(v, "-") ? 0 : 2;
        strlcpy(tz, v, n);
    }
    fclose(f);
    return r;
}

int main(int ac, char **av)
{
    time_t t = time(NULL);
    int c, statut = 0;
    while ((c = getopt(ac, av, "t:")) != -1) {
        char *f;
        if (c != 't') goto usage;
        t = strtol(optarg, &f, 10);
        if (*f || f == optarg) goto usage;
    }
    if (optind >= ac) goto usage;
    for (int i = optind; i < ac; i++) {
        char tz[32];
        int ete = 0, r = cherche(av[i], tz, sizeof tz, &ete);
        if (r == 2) { dprintf(2, "zdump: %s : decalage non entier, non pris en charge\n", av[i]); statut = 1; continue; }
        if (r) {
            /* pas une zone : une valeur NOM[+|-]heures ? */
            const char *p = av[i];
            while (isalpha((unsigned char)*p)) p++;
            int forme = p > av[i] && (isdigit((unsigned char)*p) || ((*p == '+' || *p == '-') && isdigit((unsigned char)p[1])));
            if (strchr(av[i], '/') || !forme) { dprintf(2, "zdump: %s : zone inconnue\n", av[i]); statut = 1; continue; }
            strlcpy(tz, av[i], sizeof tz);
        }
        if (ete) dprintf(2, "zdump: %s : heure d'ete non prise en compte\n", av[i]);
        setenv("TZ", tz, 1);
        tzset();
        char d[64];
        strftime(d, sizeof d, "%a %b %e %H:%M:%S %Y", localtime(&t));
        printf("%s  %s %s\n", av[i], d, tzname[0]);
    }
    return statut;
usage:
    dprintf(2, "usage: zdump [-t secondes] zone|TZ...\n");
    return 1;
}
