/* un caractere, eventuellement ecrit \n, \t... ou en octal \ooo */
static int echappe_tr(const char **p)
{
    int c = (unsigned char)*(*p)++;
    if (c != '\\' || !**p) return c;
    if (**p >= '0' && **p <= '7') {
        int v = 0;
        for (int k = 0; k < 3 && **p >= '0' && **p <= '7'; k++) v = v * 8 + *(*p)++ - '0';
        return v & 255;
    }
    c = (unsigned char)*(*p)++;
    const char *e = strchr("abfnrtv", c);
    return e && c ? "\a\b\f\n\r\t\v"[e - "abfnrtv"] : c;
}
/* [:classe:], [=c=], [x*n] et les intervalles ; *reste recoit la place du [x*] sans nombre, le caractere dans *rempli */
static int ensemble_tr(const char *s, unsigned char *v, int max, int *reste, int *rempli)
{
    int n = 0;
    if (reste) *reste = -1;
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
        if (s[0] == '[' && s[1] == '=' && s[2] && s[3] == '=' && s[4] == ']') { v[n++] = s[2]; s += 5; continue; }
        if (s[0] == '[' && s[1]) {
            const char *q = s + 1;
            int c = echappe_tr(&q);
            if (*q == '*') {
                const char *d = q + 1;
                char *f; long r = strtol(d, &f, *d == '0' ? 8 : 10);
                if (*f == ']') {
                    if (!r) { if (reste) *reste = n, *rempli = c; }
                    else while (r-- > 0 && n < max) v[n++] = c;
                    s = f + 1; continue;
                }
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
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) if (!strcmp(av[i], "--")) { i++; break; } else for (char *p = av[i] + 1; *p; p++) d |= *p == 'd', s |= *p == 's', c |= *p == 'c' || *p == 'C';
    if (i >= ac) return 2;
    static unsigned char a[512], b[512];
    int reste = -1, rempli = 0;
    int na = ensemble_tr(av[i], a, 512, NULL, NULL), nb = i + 1 < ac ? ensemble_tr(av[i + 1], b, 512, &reste, &rempli) : 0;
    if (reste >= 0 && nb < na) {                    /* [x*] : jusqu'a la longueur de la premiere chaine */
        int k = na - nb;
        if (nb + k > 512) k = 512 - nb;
        memmove(b + reste + k, b + reste, nb - reste);
        memset(b + reste, rempli, k);
        nb += k;
    }
    unsigned char ens[256] = { 0 }, serre[256] = { 0 }; int table[256];
    for (int k = 0; k < na; k++) ens[a[k]] = 1;
    if (c) for (int k = 0; k < 256; k++) ens[k] = !ens[k];
    for (int k = 0; k < 256; k++) table[k] = k;
    if (!d && nb) {
        if (c) { for (int k = 0; k < 256; k++) if (ens[k]) table[k] = b[nb - 1]; }
        else for (int k = 0; k < na; k++) table[a[k]] = b[k < nb ? k : nb - 1];
    }
    if (!d && !c && i + 1 < ac) {                   /* [:lower:] vers [:upper:] : la table de LC_CTYPE, pas les rangs */
        int haut = !strcmp(av[i], "[:lower:]") && !strcmp(av[i + 1], "[:upper:]");
        int bas = !strcmp(av[i], "[:upper:]") && !strcmp(av[i + 1], "[:lower:]");
        if (haut || bas) for (int k = 0; k < 256; k++) table[k] = haut ? toupper(k) : tolower(k);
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
