static int fait_tail(int ac, char **av)
{
    long n = 10; int i = 1, octets = 0, depuis = 0;
    for (; i < ac && (av[i][0] == '-' || av[i][0] == '+') && av[i][1]; i++) {
        const char *v = av[i];
        if (v[0] == '-' && (v[1] == 'n' || v[1] == 'c')) { octets = v[1] == 'c'; v = v[2] ? v + 2 : ++i < ac ? av[i] : "10"; }
        depuis = *v == '+';
        if (*v == '+' || *v == '-') v++;
        n = strtol(v, 0, 10);
    }
    struct tas { char *s; size_t n, cap; } t = { 0 };
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    if (!f) return 1;
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (t.n == t.cap) { t.cap = t.cap * 2 + 4096; t.s = realloc(t.s, t.cap); if (!t.s) return 1; }
        t.s[t.n++] = c;
    }
    size_t debut = 0;
    if (octets) debut = depuis ? (n > 0 ? n - 1 : 0) : t.n > (size_t)n ? t.n - n : 0;
    else if (depuis) { for (long k = 1; k < n && debut < t.n; debut++) if (t.s[debut] == '\n') k++; }
    else { debut = t.n; long k = 0; while (debut) { if (t.s[debut - 1] == '\n' && debut != t.n && ++k == n) break; debut--; } if (!n) debut = t.n; }
    if (debut < t.n) fwrite(t.s + debut, 1, t.n - debut, stdout);
    return 0;
}
