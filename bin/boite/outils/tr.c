static int echappe_tr(const char **p)
{
    int c = (unsigned char)*(*p)++;
    if (c != '\\' || !**p) return c;
    c = (unsigned char)*(*p)++;
    return c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c;
}
static int ensemble_tr(const char *s, unsigned char *v, int max)
{
    int n = 0;
    while (*s && n < max) {
        if (s[0] == '[' && s[1] == ':') {
            const char *f = strstr(s + 2, ":]");
            if (f && f - s < 12) {
                char m[24]; snprintf(m, sizeof m, "[[:"); int k = 3;
                for (const char *x = s + 2; x < f; x++) m[k++] = *x;
                strcpy(m + k, ":]]");
                for (int c = 1; c < 256 && n < max; c++) { char t[2] = { c, 0 }; if (!fnmatch(m, t, 0)) v[n++] = c; }
                s = f + 2; continue;
            }
        }
        int a = echappe_tr(&s);
        if (*s == '-' && s[1]) { s++; int b = echappe_tr(&s); for (int c = a; c <= b && n < max; c++) v[n++] = c; }
        else v[n++] = a;
    }
    return n;
}
static int fait_tr(int ac, char **av)
{
    int d = 0, s = 0, c = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) for (char *p = av[i] + 1; *p; p++) d |= *p == 'd', s |= *p == 's', c |= *p == 'c' || *p == 'C';
    if (i >= ac) return 2;
    static unsigned char a[512], b[512]; int na = ensemble_tr(av[i], a, 512), nb = i + 1 < ac ? ensemble_tr(av[i + 1], b, 512) : 0;
    unsigned char ens[256] = { 0 }, serre[256] = { 0 }; int table[256];
    for (int k = 0; k < na; k++) ens[a[k]] = 1;
    if (c) for (int k = 0; k < 256; k++) ens[k] = !ens[k];
    for (int k = 0; k < 256; k++) table[k] = k;
    if (!d && nb) {
        if (c) { for (int k = 0; k < 256; k++) if (ens[k]) table[k] = b[nb - 1]; }
        else for (int k = 0; k < na; k++) table[a[k]] = b[k < nb ? k : nb - 1];
    }
    if (s) { if (d || nb) for (int k = 0; k < nb; k++) serre[b[k]] = 1; else memcpy(serre, ens, sizeof serre); }
    int x, dernier = -1;
    while ((x = getchar()) != EOF) {
        if (d && ens[x]) continue;
        if (!d) x = table[x];
        if (s && x == dernier && serre[x]) continue;
        putchar(x); dernier = x;
    }
    return 0;
}
