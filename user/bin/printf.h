/* printf, partage par le shell et /bin/printf */
static const char *echappe(const char *s, int *c)
{
    *c = *s == 'n' ? '\n' : *s == 't' ? '\t' : *s == 'r' ? '\r' : *s == '\\' ? '\\' : *s == 'a' ? 7 : *s == 'b' ? 8 : *s == 'f' ? 12 : *s == 'v' ? 11 : -1;
    if (*s >= '0' && *s <= '7') { int v = 0, k = 0; while (k < 3 && *s >= '0' && *s <= '7') v = v * 8 + *s++ - '0', k++; *c = v; return s; }
    return *c < 0 ? s : s + 1;
}
/* argument de %b : memes echappements que le format, octal prefixe de 0, \c arrete tout */
static int met_b(const char *s)
{
    while (*s) {
        if (*s != '\\' || !s[1]) { putchar(*s++); continue; }
        if (s[1] == 'c') return 1;
        if (s[1] == '0') { int v = 0, k = 0; s += 2; while (k < 3 && *s >= '0' && *s <= '7') v = v * 8 + *s++ - '0', k++; putchar(v); continue; }
        int c; const char *q = echappe(s + 1, &c);
        if (c < 0) { putchar('\\'); s++; } else { putchar(c); s = q; }
    }
    return 0;
}
static int fmt_printf(int ac, char **av)
{
    int k = 1, err = 0;
    if (ac > 1 && !strcmp(av[1], "--")) k++;
    if (k >= ac) { dprintf(2, "usage: printf format [argument...]\n"); return 2; }
    const char *f = av[k++];
    do {
        int avant = k;
        for (const char *p = f; *p;) {
            if (*p == '\\' && p[1]) { int c; const char *q = echappe(p + 1, &c); if (c < 0) { putchar('\\'); p++; } else { putchar(c); p = q; } continue; }
            if (*p != '%') { putchar(*p++); continue; }
            if (p[1] == '%') { putchar('%'); p += 2; continue; }
            char spec[24]; int n = 0, etoiles[2], ne = 0;
            spec[n++] = *p++;
            while (*p && strchr("-+ #0123456789.*", *p) && n < 16) {
                if (*p == '*' && ne < 2) etoiles[ne++] = k < ac ? atoi(av[k++]) : 0;
                spec[n++] = *p++;
            }
            char t = *p ? *p++ : 0;
            const char *arg = k < ac ? av[k++] : "";
#define ECRIT(v) do { if (ne == 2) printf(spec, etoiles[0], etoiles[1], v); else if (ne) printf(spec, etoiles[0], v); else printf(spec, v); } while (0)
            if (t == 'b') { if (met_b(arg)) return err; }
            else if (t == 's') { spec[n++] = 's'; spec[n] = 0; ECRIT(arg); }
            else if (t == 'c') { spec[n++] = 'c'; spec[n] = 0; if (*arg) ECRIT(*arg); }
            else if (t && strchr("diouxX", t)) {
                long v = 0;
                if (*arg == '\'' || *arg == '"') v = (unsigned char)arg[1];
                else if (*arg) {
                    char *fin; v = strtol(arg, &fin, 0);
                    if (*fin || fin == arg) { dprintf(2, "printf: %s : nombre incorrect\n", arg); err = 1; }
                }
                spec[n++] = 'l'; spec[n++] = t; spec[n] = 0; ECRIT(v);
            } else { dprintf(2, "printf: format incorrect\n"); return 1; }
#undef ECRIT
        }
        if (k == avant) break;
    } while (k < ac);
    return err;
}
