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
static int lit_interne(int ac, char **av)
{
    int i = 1, brut = 0;
    if (i < ac && !strcmp(av[i], "-r")) brut = 1, i++;
    struct tampon l = { 0 }; ajoute_s(&l, "");
    char c; ssize_t r;
    while ((r = read(0, &c, 1)) == 1 && c != '\n') {
        if (c == '\\' && !brut) { if (read(0, &c, 1) != 1) break; if (c == '\n') continue; }
        ajoute(&l, c);
    }
    const char *ifs = lit_var("IFS"); if (!ifs) ifs = " \t\n";
    char *p = l.s;
    while (*p && strchr(ifs, *p) && strchr(" \t\n", *p)) p++;
    if (i >= ac) pose_var("REPLY", p, 0);
    for (; i < ac; i++) {
        char *d = p;
        if (i == ac - 1) {
            size_t n = strlen(d);
            while (n && strchr(ifs, d[n - 1]) && strchr(" \t\n", d[n - 1])) d[--n] = 0;
        } else {
            while (*p && !strchr(ifs, *p)) p++;
            if (*p) { *p++ = 0; while (*p && strchr(ifs, *p) && strchr(" \t\n", *p)) p++; }
        }
        pose_var(av[i], d, 0);
    }
    free(l.s);
    return r == 1 ? 0 : 1;
}
