/* jot [-cnr] [-b mot] [-p precision] [-s sep] [-w format] nombre [debut [fin [pas]]] : suites de valeurs */
#include "libc.h"
#include <unistd.h>

static int usage(void)
{
    dprintf(2, "usage: jot [-cnr] [-b mot] [-p precision] [-s sep] [-w format] nombre [debut [fin [pas]]]\n");
    return 1;
}
/* un format n'est accepte qu'avec une seule conversion, d'un type connu : il part a printf */
static int conversion(const char *f)
{
    int genre = 0;
    for (; *f; f++) {
        if (*f != '%') continue;
        if (*++f == '%') continue;
        if (genre) return 0;
        while (*f && strchr("-+ #0", *f)) f++;
        while (isdigit((unsigned char)*f)) f++;
        if (*f == '.') for (f++; isdigit((unsigned char)*f); f++) { }
        if (!*f) return 0;
        if (strchr("dicoxX", *f)) genre = *f;
        else if (strchr("eEfgG", *f)) genre = 'f';
        else return 0;
    }
    return genre;
}

int main(int ac, char **av)
{
    const char *mot = NULL, *sep = "\n", *format = NULL;
    int i = 1, hasard = 0, car = 0, fin_ligne = 1, prec = -1, genre = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1] && !isdigit((unsigned char)av[i][1]) && av[i][1] != '.'; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-r")) hasard = 1;
        else if (!strcmp(av[i], "-c")) car = 1;
        else if (!strcmp(av[i], "-n")) fin_ligne = 0;
        else if (i + 1 < ac && !strcmp(av[i], "-b")) mot = av[++i];
        else if (i + 1 < ac && !strcmp(av[i], "-s")) sep = av[++i];
        else if (i + 1 < ac && !strcmp(av[i], "-w")) format = av[++i];
        else if (i + 1 < ac && !strcmp(av[i], "-p")) {
            prec = atoi(av[++i]);
            if (prec < 0 || prec > 15) return usage();
        } else return usage();
    }
    if (ac - i < 1 || ac - i > 4) return usage();
    double v[4] = { 100, 1, 100, 1 };           /* nombre, debut, fin, pas */
    int donne[4] = { 0 }, decimales = 0;
    for (int k = 0; i + k < ac; k++) {
        const char *a = av[i + k];
        if (!strcmp(a, "-")) continue;
        char *p;
        v[k] = strtod(a, &p);
        if (p == a || *p) return usage();
        donne[k] = 1;
        const char *point = strchr(a, '.');
        if (k && point && (int)strlen(point + 1) > decimales) decimales = strlen(point + 1);
    }
    if (prec < 0) prec = decimales > 15 ? 15 : decimales;
    if (format && !(genre = conversion(format))) { dprintf(2, "jot: format refuse\n"); return 1; }
    long n = donne[0] ? (long)v[0] : 100;
    if (n < 0) return usage();
    double debut = v[1], fin = v[2], pas = v[3];
    if (!donne[0] && (donne[1] || donne[2])) {  /* le nombre se deduit des bornes et du pas */
        if (!donne[3]) pas = fin < debut ? -1 : 1;
        if (!pas || (fin - debut) / pas < 0) return usage();
        n = (long)((fin - debut) / pas + 1e-9) + 1;
    } else if (donne[2] && !donne[1]) debut = fin - (n - 1) * pas;
    else if (donne[2] && !donne[3]) pas = n > 1 ? (fin - debut) / (n - 1) : 0;
    else if (!donne[2]) fin = debut + (n - 1) * pas;
    for (long k = 0; k < n || (!n && donne[0]); k++) {     /* nombre 0 : sans fin */
        double x = debut + k * pas;
        if (hasard) {
            unsigned long alea;
            if (getentropy(&alea, sizeof alea)) { perror("jot"); return 1; }
            if (prec || genre == 'f') x = debut + (fin - debut) * (double)(alea >> 11) / 9007199254740992.0;
            else {
                long bas = (long)(debut < fin ? debut : fin), haut = (long)(debut < fin ? fin : debut);
                x = bas + (long)(alea % (unsigned long)(haut - bas + 1));
            }
        }
        if (k) fputs(sep, stdout);
        if (format) { if (genre == 'f') printf(format, x); else printf(format, (int)x); }
        else {
            if (mot) fputs(mot, stdout);
            else if (car) putchar((int)x);
            else if (prec) printf("%.*f", prec, x);
            else printf("%ld", (long)x);
        }
        if (ferror(stdout)) return 1;
    }
    if (fin_ligne && n) putchar('\n');
    return fflush(stdout) ? 1 : 0;
}
