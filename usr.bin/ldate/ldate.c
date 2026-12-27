/* ldate : date et nombres selon les fichiers /usr/share/locale/<nom>.loc */
#include <libc.h>
#include <stddef.h>

#define DOSSIER "/usr/share/locale"

struct locale { char jours[160], courts[80], mois[200], mois_courts[96], date[64], decimale[4], milliers[4]; };

static int charge(const char *nom, struct locale *x)
{
    static const struct { const char *cle; size_t place, taille; } champs[] = {
#define CHAMP(c, n) { c, offsetof(struct locale, n), sizeof ((struct locale *)0)->n }
        CHAMP("jours", jours), CHAMP("jours_courts", courts), CHAMP("mois", mois), CHAMP("mois_courts", mois_courts),
        CHAMP("date", date), CHAMP("decimale", decimale), CHAMP("milliers", milliers) };
    char chemin[PATH_MAX], l[256];
    if (strchr(nom, '/')) return -1;
    snprintf(chemin, sizeof chemin, DOSSIER "/%s.loc", nom);
    FILE *f = fopen(chemin, "r");
    if (!f) return -1;
    memset(x, 0, sizeof *x);
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0;
        char *v = strchr(l, '=');
        if (!v) continue;
        *v++ = 0;
        for (int i = 0; i < (int)(sizeof champs / sizeof *champs); i++)
            if (!strcmp(l, champs[i].cle)) snprintf((char *)x + champs[i].place, champs[i].taille, "%s", v);
    }
    fclose(f);
    return 0;
}

/* le n-ieme element d'une liste separee par des virgules */
static void element(const char *liste, int n)
{
    while (n && *liste) if (*liste++ == ',') n--;
    while (*liste && *liste != ',') putchar(*liste++);
}

static int ecrit_date(const struct locale *x, const char *f, const struct tm *t)
{
    for (; *f; f++) {
        if (*f != '%') { putchar(*f); continue; }
        switch (*++f) {
        case 'A': element(x->jours, t->tm_wday); break;
        case 'a': element(x->courts, t->tm_wday); break;
        case 'B': element(x->mois, t->tm_mon); break;
        case 'b': element(x->mois_courts, t->tm_mon); break;
        case 'd': printf("%02d", t->tm_mday); break;
        case 'e': printf("%d", t->tm_mday); break;
        case 'm': printf("%02d", t->tm_mon + 1); break;
        case 'Y': printf("%d", t->tm_year + 1900); break;
        case 'H': printf("%02d", t->tm_hour); break;
        case 'M': printf("%02d", t->tm_min); break;
        case 'S': printf("%02d", t->tm_sec); break;
        case '%': putchar('%'); break;
        default: dprintf(2, "ldate: conversion non prise en charge\n"); return 1;
        }
    }
    putchar('\n');
    return 0;
}

/* un nombre ecrit avec un point decimal, reecrit avec les separateurs de la locale */
static int ecrit_nombre(const struct locale *x, const char *s)
{
    const char *p = s + (*s == '-' || *s == '+');
    size_t e = strspn(p, "0123456789");
    const char *q = p + e;
    if (!e || (*q && (*q != '.' || !q[1] || q[1 + strspn(q + 1, "0123456789")]))) {
        dprintf(2, "ldate: nombre incorrect : %s\n", s);
        return 2;
    }
    if (*s == '-') putchar('-');
    for (size_t i = 0; i < e; i++) {
        if (i && (e - i) % 3 == 0) fputs(x->milliers, stdout);
        putchar(p[i]);
    }
    if (*q) printf("%s%s", x->decimale, q + 1);
    putchar('\n');
    return 0;
}

static int liste(void)
{
    DIR *d = opendir(DOSSIER);
    if (!d) { perror(DOSSIER); return 2; }
    for (struct dirent *e; (e = readdir(d));) {
        char *point = strstr(e->d_name, ".loc");
        if (point && !point[4]) { *point = 0; puts(e->d_name); }
    }
    closedir(d);
    return 0;
}

int main(int ac, char **av)
{
    const char *nom = getenv("LC_TIME"), *nombre = NULL, *format = NULL;
    time_t t = time(0);
    if (!nom || !*nom || !strcmp(nom, "C") || !strcmp(nom, "POSIX")) nom = "fr_FR";
    for (int i = 1; i < ac; i++) {
        if (!strcmp(av[i], "-a")) return liste();
        else if (!strcmp(av[i], "-l") && i + 1 < ac) nom = av[++i];
        else if (!strcmp(av[i], "-n") && i + 1 < ac) nombre = av[++i];
        else if (!strcmp(av[i], "-t") && i + 1 < ac) t = strtol(av[++i], 0, 10);
        else if (*av[i] == '+') format = av[i] + 1;
        else { dprintf(2, "usage: ldate [-l locale] [-t secondes] [+format] | [-l locale] -n nombre | -a\n"); return 2; }
    }
    static struct locale x;
    if (charge(nom, &x)) { dprintf(2, "ldate: locale inconnue : %s\n", nom); return 1; }
    if (nombre) return ecrit_nombre(&x, nombre);
    struct tm *m = localtime(&t);
    return ecrit_date(&x, format ? format : x.date, m);
}
