static int test_et(char **a, int *i, int n)
{
    int r = test_primaire(a, i, n);
    while (*i < n && !strcmp(a[*i], "-a")) { (*i)++; int d = test_primaire(a, i, n); r = r && d; }
    return r;
}
static int test_expr(char **a, int *i, int n)
{
    int r = test_et(a, i, n);
    while (*i < n && !strcmp(a[*i], "-o")) { (*i)++; int d = test_et(a, i, n); r = r || d; }
    return r;
}
#include "../../printf.h"
/* read [-r] [-d delimiteur] var... : un caractere precede de "\" (sans -r) ne separe jamais deux champs */
static int lit_interne(int ac, char **av)
{
    int i = 1, brut = 0; char delim = '\n';
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'r') brut = 1;
            else if (*o == 'd') { const char *v = o[1] ? o + 1 : ++i < ac ? av[i] : NULL; if (!v) { dprintf(2, "read: -d : valeur manquante\n"); return 2; } delim = *v; break; }
            else { dprintf(2, "usage: read [-r] [-d delimiteur] variable...\n"); return 2; }
        }
    }
    struct tampon l = { 0 }, q = { 0 }; ajoute_s(&l, ""); ajoute_s(&q, "");
    char c; ssize_t r;
    while ((r = read(0, &c, 1)) == 1 && c != delim) {
        int protege = 0;
        if (c == '\\' && !brut) {
            if (read(0, &c, 1) != 1) break;
            if (c == '\n') continue;
            protege = 1;
        }
        ajoute(&l, c); ajoute(&q, protege ? '1' : '0');
    }
    const char *ifs = lit_var("IFS"); if (!ifs) ifs = " \t\n";
#define SEPARE(j) (q.s[j] == '0' && strchr(ifs, l.s[j]))
#define BLANC(j) (SEPARE(j) && strchr(" \t\n", l.s[j]))
    size_t p = 0, n = l.n;
    while (p < n && BLANC(p)) p++;
    while (n > p && BLANC(n - 1)) n--;
    if (i >= ac) { l.s[n] = 0; pose_var("REPLY", l.s + p, 0); }
    for (; i < ac; i++) {
        size_t d = p, f = p;
        while (f < n && !SEPARE(f)) f++;
        size_t s = f;                       /* apres le separateur : blancs, un autre caractere, blancs */
        while (s < n && BLANC(s)) s++;
        if (s < n && SEPARE(s) && !BLANC(s)) s++;
        while (s < n && BLANC(s)) s++;
        if (i == ac - 1) {                  /* la derniere variable prend le reste */
            if (s < n) f = n;
            p = n;
        } else p = s < n ? s : n;
        char *v = copie(l.s + d, f - d);
        pose_var(av[i], v, 0);
        free(v);
    }
#undef SEPARE
#undef BLANC
    free(l.s); free(q.s);
    return r == 1 ? 0 : 1;
}
