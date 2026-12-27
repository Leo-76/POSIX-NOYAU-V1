/* ---------- uuencode, uudecode ---------- */
static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static int fait_uuencode(int ac, char **av)
{
    int i = 1, m = 0;
    if (i < ac && !strcmp(av[i], "-m")) m = 1, i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (ac - i < 1 || ac - i > 2) return usage("uuencode [-m] [fichier] nom");
    FILE *f = ouvre(ac - i == 2 ? av[i] : NULL);
    if (!f) return 1;
    struct stat s = { 0 }; fstat(fileno(f), &s);
    printf("begin%s %o %s\n", m ? "-base64" : "", (ac - i == 2 ? s.st_mode : 0644) & 0777, av[ac - 1]);
    unsigned char b[57]; size_t n, max = m ? 57 : 45;
    while ((n = fread(b, 1, max, f))) {
        memset(b + n, 0, sizeof b - n);
        if (!m) putchar(n ? (int)n + 32 : '`');
        for (size_t k = 0; k < n; k += 3) {
            unsigned v = b[k] << 16 | b[k + 1] << 8 | b[k + 2];
            for (int j = 0; j < 4; j++) {
                unsigned c = v >> (18 - 6 * j) & 63;
                if (m) putchar(k + j > n ? '=' : b64[c]); else putchar(c ? c + 32 : '`');
            }
        }
        putchar('\n');
    }
    puts(m ? "====" : "`\nend");
    ferme(f);
    return erreur;
}
