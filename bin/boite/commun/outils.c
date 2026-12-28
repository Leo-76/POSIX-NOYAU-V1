static int usage(const char *texte);
static char *valeur(char *o, int *i, int ac, char **av);
static int erreur;
static void echec(const char *s) { perror(s); erreur = 1; }
static void copie_flux(int e, int s) { char b[4096]; ssize_t n; while ((n = read(e, b, sizeof b)) > 0) if (write(s, b, n) != n) { echec("ecriture"); break; } if (n < 0) echec("lecture"); }
static void droits(mode_t m, char *d)
{
    d[0] = S_ISDIR(m) ? 'd' : S_ISLNK(m) ? 'l' : S_ISCHR(m) ? 'c' : S_ISFIFO(m) ? 'p' : '-';
    for (int i = 0; i < 9; i++) d[i + 1] = (m & (0400 >> i)) ? "rwx"[i % 3] : '-';
    if (m & S_ISUID) d[3] = 's';
    if (m & S_ISVTX) d[9] = 't';
    d[10] = 0;
}
