/* getent base [cle...] : une entree des bases du systeme (passwd, group, hosts, services, protocols,
   networks, shells). Sans cle, tout le fichier. Code 1 : base inconnue ; 2 : cle absente. */
#include <libc.h>

static const char *const bases[] = { "passwd", "group", "hosts", "services", "protocols", "networks", "shells" };
/* colonnes separees par des blancs ou des « : » ; les cles sont le nom, les alias et le numero */
static int correspond(int base, char *l, const char *cle)
{
    const char *sep = base < 2 ? ":" : " \t";
    int k = 0;
    for (char *m = l, *s; m; m = s, k++) {
        s = strpbrk(m, sep);
        if (s) *s++ = 0;
        if (!*m && base >= 2) { k--; continue; }
        if (base < 2) { if ((k == 0 || k == 2) && !strcmp(m, cle)) return 1; }
        else if (base == 3 && k == 1) {                     /* numero/protocole */
            char *p = strchr(m, '/');
            if (!strcmp(m, cle) || (p && (size_t)(p - m) == strlen(cle) && !strncmp(m, cle, p - m))) return 1;
        } else if (!strcmp(m, cle)) return 1;
    }
    return 0;
}

int main(int ac, char **av)
{
    int b = -1;
    for (int i = 0; ac > 1 && i < 7; i++) if (!strcmp(av[1], bases[i])) b = i;
    if (b < 0) { dprintf(2, "usage: getent passwd|group|hosts|services|protocols|networks|shells [cle...]\n"); return 1; }
    char chemin[32];
    snprintf(chemin, sizeof chemin, "/etc/%s", bases[b]);
    FILE *f = fopen(chemin, "r");
    if (!f) { perror(chemin); return 1; }
    char *l = NULL, t[1024];
    size_t c = 0;
    int rendu = 0;
    for (int i = 2; i == 2 || i < ac; i++) {
        const char *cle = ac > 2 ? av[i] : NULL;
        int trouve = 0;
        rewind(f);
        while (getline(&l, &c, f) > 0) {
            l[strcspn(l, b < 2 ? "\n" : "#\n")] = 0;
            if (!l[strspn(l, " \t")]) continue;
            strlcpy(t, l, sizeof t);
            if (cle && !correspond(b, t, cle)) continue;
            puts(l);
            trouve = 1;
            if (cle) break;
        }
        if (cle && !trouve) rendu = 2;
    }
    return fflush(stdout) ? 1 : rendu;
}
