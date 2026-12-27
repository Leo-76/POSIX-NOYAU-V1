/* tzsel zone | -l [texte] : la valeur de TZ d'une zone, lue dans /usr/share/zoneinfo/zones.tab */
#include <libc.h>

#define TABLE "/usr/share/zoneinfo/zones.tab"

int main(int ac, char **av)
{
    int liste = ac > 1 && !strcmp(av[1], "-l");
    if (liste ? ac > 3 : ac != 2) { dprintf(2, "usage: tzsel zone | tzsel -l [texte]\n"); return 2; }
    FILE *f = fopen(TABLE, "r");
    if (!f) { perror(TABLE); return 2; }
    char l[160];
    int trouve = 0;
    while (fgets(l, sizeof l, f)) {
        if (*l == '#' || *l == '\n') continue;
        l[strcspn(l, "\n")] = 0;
        char *zone = l, *tz = strchr(l, ' ');
        if (!tz) continue;
        *tz++ = 0;
        char *ete = strchr(tz, ' ');
        if (!ete || !ete[1] || !ete[2]) continue;
        *ete++ = 0;
        const char *lieu = ete + 2;
        if (liste) {
            if (ac == 3 && !strstr(zone, av[2])) continue;
            printf("%-22s %-8s %s\n", zone, tz, lieu);
            trouve = 1;
            continue;
        }
        if (strcmp(zone, av[1])) continue;
        fclose(f);
        if (!strcmp(tz, "-")) { dprintf(2, "tzsel: %s : decalage non entier, non pris en charge\n", zone); return 1; }
        if (*ete == 'o') dprintf(2, "tzsel: %s : heure d'ete non prise en compte\n", zone);
        printf("TZ=%s\n", tz);
        return 0;
    }
    fclose(f);
    if (!trouve) dprintf(2, "tzsel: zone inconnue\n");
    return !trouve;
}
