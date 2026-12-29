/* ministat [fichier...] : pour les nombres de chaque fichier (le premier de chaque ligne), effectif,
   minimum, maximum, mediane, moyenne et ecart type (echantillon). */
#include <libc.h>
#include <math.h>

#define MAX 65536
static double v[MAX];

static int compare(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static int traite(const char *nom)
{
    FILE *f = strcmp(nom, "-") ? fopen(nom, "r") : stdin;
    if (!f) { perror(nom); return 1; }
    char l[256], *fin;
    int n = 0;
    while (fgets(l, sizeof l, f)) {
        double x = strtod(l, &fin);
        if (fin == l) continue;
        if (n == MAX) { dprintf(2, "ministat: %s : trop de valeurs\n", nom); break; }
        v[n++] = x;
    }
    if (f != stdin) fclose(f);
    if (!n) { dprintf(2, "ministat: %s : aucun nombre\n", nom); return 1; }
    qsort(v, n, sizeof *v, compare);
    double somme = 0, carres = 0;
    for (int i = 0; i < n; i++) somme += v[i];
    double moy = somme / n;
    for (int i = 0; i < n; i++) carres += (v[i] - moy) * (v[i] - moy);
    printf("%-12s n=%d min=%g max=%g mediane=%g moyenne=%g ecart=%g\n", nom, n, v[0], v[n - 1],
           n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2, moy, n > 1 ? sqrt(carres / (n - 1)) : 0.0);
    return 0;
}

int main(int ac, char **av)
{
    int rendu = 0;
    if (ac == 1) rendu = traite("-");
    for (int i = 1; i < ac; i++) rendu |= traite(av[i]);
    return fflush(stdout) ? 1 : rendu;
}
