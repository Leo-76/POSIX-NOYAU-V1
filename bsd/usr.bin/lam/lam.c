/* lam [-f [-]min[.max]] [-p [-]min[.max]] [-s sep] [-S sep] [-t c] fichier... : fichiers cote a cote */
#include "libc.h"

#define MAX 20
struct source { FILE *f; const char *sep, *format; int garde, complete, fini; char *ligne; size_t cap; };

static int usage(void)
{
    dprintf(2, "usage: lam [-f min.max] [-p min.max] [-s sep] [-S sep] [-t c] fichier...\n");
    return 1;
}
static void colonne(const char *format, const char *s)
{
    if (!format) { fputs(s, stdout); return; }
    char *p;
    int gauche = *format == '-';
    long min = strtol(format + gauche, &p, 10), max = *p == '.' ? strtol(p + 1, &p, 10) : -1;
    int n = strlen(s);
    if (max >= 0 && n > max) n = max;
    long vide = min > n ? min - n : 0;
    for (long k = 0; !gauche && k < vide; k++) putchar(' ');
    fwrite(s, 1, n, stdout);
    for (long k = 0; gauche && k < vide; k++) putchar(' ');
}

int main(int ac, char **av)
{
    struct source t[MAX] = { 0 };
    int n = 0, coupe = '\n';
    const char *sep = "", *colle = "", *format = NULL;
    int garde = 0, complete = 0;
    for (int i = 1; i < ac; i++) {
        if (av[i][0] == '-' && av[i][1]) {
            char o = av[i][1];
            const char *v = av[i][2] ? av[i] + 2 : i + 1 < ac ? av[++i] : NULL;
            if (!v) return usage();
            if (o == 's') sep = v;
            else if (o == 'S') colle = sep = v;
            else if (o == 'f') format = v;
            else if (o == 'p') { format = v; complete = 1; }
            else if (o == 't') coupe = (unsigned char)*v;
            else return usage();
            continue;
        }
        if (n == MAX) { dprintf(2, "lam: pas plus de %d fichiers\n", MAX); return 1; }
        t[n] = (struct source){ .sep = sep, .format = format, .garde = garde, .complete = complete };
        if (!(t[n].f = strcmp(av[i], "-") ? fopen(av[i], "r") : stdin)) { perror(av[i]); return 1; }
        n++;
        sep = colle; format = NULL; complete = 0;     /* -S reste, les autres ne servent qu'une fois */
    }
    if (!n) return usage();
    for (;;) {
        int lus = 0;
        char *lu[MAX];
        for (int k = 0; k < n; k++) {
            lu[k] = NULL;
            ssize_t l = t[k].fini ? -1 : getdelim(&t[k].ligne, &t[k].cap, coupe, t[k].f);
            if (l <= 0) { t[k].fini = 1; continue; }
            if (t[k].ligne[l - 1] == coupe) t[k].ligne[l - 1] = 0;
            lu[k] = t[k].ligne;
            lus++;
        }
        if (!lus) break;
        for (int k = 0; k < n; k++) {
            fputs(t[k].sep, stdout);
            if (lu[k]) colonne(t[k].format, lu[k]);
            else if (t[k].complete) colonne(t[k].format, "");
        }
        if (*sep) fputs(sep, stdout);
        putchar(coupe);
        if (ferror(stdout)) return 1;
    }
    return fflush(stdout) ? 1 : 0;
}
