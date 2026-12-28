static int fait_tail(int ac, char **av)
{
    long n = 10; int i = 1, octets = 0, depuis = 0, suivre = 0, envers = 0, compte = 0;
    for (; i < ac && (av[i][0] == '-' || av[i][0] == '+') && av[i][1]; i++) {
        const char *v = av[i];
        if (!strcmp(v, "--")) { i++; break; }
        while (v[0] == '-' && (v[1] == 'f' || v[1] == 'r')) {          /* seuls ou colles devant -n */
            if (v[1] == 'f') suivre = 1; else envers = 1;
            if (!v[2]) break;
            memmove((char *)v + 1, v + 2, strlen(v + 2) + 1);
        }
        if (!strcmp(v, "-f") || !strcmp(v, "-r")) continue;
        compte = 1;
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
    if (envers && !compte) depuis = 1, n = 1;          /* -r seul : tout le fichier */
    if (octets) debut = depuis ? (n > 0 ? n - 1 : 0) : t.n > (size_t)n ? t.n - n : 0;
    else if (depuis) { for (long k = 1; k < n && debut < t.n; debut++) if (t.s[debut] == '\n') k++; }
    else { debut = t.n; long k = 0; while (debut) { if (t.s[debut - 1] == '\n' && debut != t.n && ++k == n) break; debut--; } if (!n) debut = t.n; }
    if (envers)
        for (size_t fin = t.n, k = t.n; k > debut; k--) {
            if (k - 1 != debut && t.s[k - 2] != '\n') continue;
            fwrite(t.s + k - 1, 1, fin - (k - 1), stdout);
            fin = k - 1;
        }
    else if (debut < t.n) fwrite(t.s + debut, 1, t.n - debut, stdout);
    struct stat st;
    if (suivre && !envers && !fstat(fileno(f), &st) && (S_ISREG(st.st_mode) || (i < ac && S_ISFIFO(st.st_mode)))) {
        fflush(stdout);
        clearerr(f);
        for (;;) {                                  /* jusqu'a interruption */
            while ((c = fgetc(f)) != EOF) putchar(c);
            if (fflush(stdout)) return 1;
            clearerr(f);
            sleep(1);
        }
    }
    return 0;
}
