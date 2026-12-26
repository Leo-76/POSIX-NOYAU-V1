/* Second lot d'utilitaires (chgrp comm join paste split tty cksum dd diff ps), options usuelles seulement */

static int fait_chgrp(int ac, char **av)
{
    int h = ac > 1 && !strcmp(av[1], "-h");
    if (h) av++, ac--;
    if (ac < 3) { dprintf(2, "usage: chgrp [-h] groupe fichier...\n"); return 2; }
    char *fin; struct group *g = getgrnam(av[1]);
    gid_t gid = g ? g->gr_gid : (gid_t)strtoul(av[1], &fin, 10);
    if (!g && (!*av[1] || *fin)) { dprintf(2, "chgrp: groupe inconnu : %s\n", av[1]); return 1; }
    for (int i = 2; i < ac; i++) if (h ? lchown(av[i], (uid_t)-1, gid) : chown(av[i], (uid_t)-1, gid)) echec(av[i]);
    return erreur;
}
static int fait_tty(int ac, char **av)
{
    int muet = ac > 1 && !strcmp(av[1], "-s"), oui = isatty(0);
    if (!muet) puts(oui ? ttyname(0) : "not a tty");
    return !oui;
}
static unsigned crc_octet(unsigned c, unsigned char o)
{
    c ^= (unsigned)o << 24;
    for (int k = 0; k < 8; k++) c = c & 0x80000000u ? (c << 1) ^ 0x04c11db7u : c << 1;
    return c;
}
static int fait_cksum(int ac, char **av)
{
    int i = 1;
    do {
        const char *nom = i < ac ? av[i] : NULL;
        int f = nom ? open(nom, O_RDONLY) : 0;
        if (f < 0) { echec(nom); continue; }
        unsigned c = 0; unsigned long n = 0; unsigned char b[1024]; ssize_t r;
        while ((r = read(f, b, sizeof b)) > 0) { for (ssize_t k = 0; k < r; k++) c = crc_octet(c, b[k]); n += r; }
        if (r < 0) echec(nom ? nom : "lecture");
        for (unsigned long l = n; l; l >>= 8) c = crc_octet(c, l & 0xff);
        printf("%u %lu", ~c, n);
        if (nom) printf(" %s", nom);
        printf("\n");
        if (nom) close(f);
    } while (++i < ac);
    return erreur;
}
static long taille_de(const char *s)
{
    char *fin; long v = strtol(s, &fin, 10);
    if (*fin == 'k') v *= 1024, fin++; else if (*fin == 'b') v *= 512, fin++;
    return *fin ? -1 : v;
}
static int fait_dd(int ac, char **av)
{
    const char *si = NULL, *of = NULL; long bs = 512, nb = -1, saute = 0, place = 0; int tronque = 1;
    for (int i = 1; i < ac; i++) {
        char *a = av[i];
        if (!strncmp(a, "if=", 3)) si = a + 3;
        else if (!strncmp(a, "of=", 3)) of = a + 3;
        else if (!strncmp(a, "bs=", 3)) bs = taille_de(a + 3);
        else if (!strncmp(a, "count=", 6)) nb = taille_de(a + 6);
        else if (!strncmp(a, "skip=", 5)) saute = taille_de(a + 5);
        else if (!strncmp(a, "seek=", 5)) place = taille_de(a + 5);
        else if (!strcmp(a, "conv=notrunc")) tronque = 0;
        else { dprintf(2, "dd: operande non pris en charge : %s\n", a); return 2; }
    }
    if (bs <= 0 || bs > 1 << 20 || saute < 0 || place < 0) { dprintf(2, "dd: nombre invalide\n"); return 2; }
    int e = si ? open(si, O_RDONLY) : 0, s = of ? open(of, O_WRONLY | O_CREAT, 0666) : 1;
    if (e < 0) { echec(si); return 1; }
    if (s < 0) { echec(of); return 1; }
    char *b = malloc(bs);
    if (!b) { echec("dd"); return 1; }
    for (long k = 0; k < saute; k++) if (read(e, b, bs) <= 0) break;
    if (of) {
        if (place && lseek(s, place * bs, SEEK_SET) < 0) { echec(of); return 1; }
        if (tronque && ftruncate(s, place * bs)) { echec(of); return 1; }
    }
    long plein = 0, partiel = 0, plein_s = 0, partiel_s = 0; ssize_t r = 0;
    while (nb < 0 || plein + partiel < nb) {
        if ((r = read(e, b, bs)) <= 0) break;
        if (r == bs) plein++; else partiel++;
        if (write(s, b, r) != r) { echec("ecriture"); break; }
        if (r == bs) plein_s++; else partiel_s++;
    }
    if (r < 0) echec("lecture");
    dprintf(2, "%ld+%ld records in\n%ld+%ld records out\n", plein, partiel, plein_s, partiel_s);
    return erreur;
}
static int fait_comm(int ac, char **av)
{
    int montre = 7, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++)
        for (char *p = av[i] + 1; *p; p++)
            if (*p >= '1' && *p <= '3') montre &= ~(1 << (*p - '1')); else { dprintf(2, "usage: comm [-123] f1 f2\n"); return 2; }
    if (ac - i != 2) { dprintf(2, "usage: comm [-123] f1 f2\n"); return 2; }
    struct lignes a = { 0 }, b = { 0 };
    lit_tout(&a, i + 1, av, i); lit_tout(&b, ac, av, i + 1);
    for (int x = 0, y = 0; x < a.n || y < b.n; ) {
        int r = x >= a.n ? 1 : y >= b.n ? -1 : strcmp(a.v[x], b.v[y]);
        int col = r < 0 ? 0 : r > 0 ? 1 : 2;
        const char *l = r > 0 ? b.v[y] : a.v[x];
        if (montre & (1 << col)) { for (int k = 0; k < col; k++) if (montre & (1 << k)) putchar('\t'); puts(l); }
        if (r <= 0) x++;
        if (r >= 0) y++;
    }
    return erreur;
}
/* champ n (a partir de 1) : debut et longueur ; sep nul = suites de blancs */
static const char *champ(const char *l, int sep, int n, int *lg)
{
    const char *p = l;
    for (int k = 1; ; k++) {
        if (!sep) while (*p == ' ' || *p == '\t') p++;
        const char *f = p;
        while (*f && (sep ? *f != sep : *f != ' ' && *f != '\t')) f++;
        if (k == n) { *lg = f - p; return p; }
        if (!*f) return NULL;
        p = f + 1;
    }
}
static int cle_join(const char *a, int ca, const char *b, int cb, int sep)
{
    int m = 0, n = 0; const char *x = champ(a, sep, ca, &m), *y = champ(b, sep, cb, &n);
    if (!x) m = 0;
    if (!y) n = 0;
    int k = m < n ? m : n, r = k ? strncmp(x, y, k) : 0;
    return r ? r : m - n;
}
static void sort_join(const char *a, int ca, const char *b, int cb, int sep)
{
    char s = sep ? sep : ' '; int n = 0;
    const char *c = champ(a ? a : b, sep, a ? ca : cb, &n);
    if (c) fwrite(c, 1, n, stdout);
    for (int cote = 0; cote < 2; cote++) {
        const char *l = cote ? b : a; int saute = cote ? cb : ca;
        if (!l) continue;
        for (int k = 1; (c = champ(l, sep, k, &n)); k++) {
            if (!sep && !n && !c[0]) break;
            if (k != saute) { putchar(s); fwrite(c, 1, n, stdout); }
        }
    }
    putchar('\n');
}
static int fait_join(int ac, char **av)
{
    int c1 = 1, c2 = 1, sep = 0, seuls = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char o = av[i][1]; const char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        if (o == '1') c1 = atoi(v); else if (o == '2') c2 = atoi(v); else if (o == 't') sep = *v;
        else if (o == 'a' && (*v == '1' || *v == '2')) seuls |= 1 << (*v - '1');
        else { dprintf(2, "join: -%c non pris en charge\n", o); return 2; }
    }
    if (ac - i != 2 || c1 < 1 || c2 < 1) { dprintf(2, "usage: join [-1 n] [-2 n] [-t c] [-a n] f1 f2\n"); return 2; }
    struct lignes a = { 0 }, b = { 0 };
    lit_tout(&a, i + 1, av, i); lit_tout(&b, ac, av, i + 1);
    int x = 0, y = 0;
    while (x < a.n || y < b.n) {
        int r = x >= a.n ? 1 : y >= b.n ? -1 : cle_join(a.v[x], c1, b.v[y], c2, sep);
        if (r < 0) { if (seuls & 1) sort_join(a.v[x], c1, NULL, c2, sep); x++; }
        else if (r > 0) { if (seuls & 2) sort_join(NULL, c1, b.v[y], c2, sep); y++; }
        else {
            int fin = y;
            while (fin < b.n && !cle_join(a.v[x], c1, b.v[fin], c2, sep)) fin++;
            do { for (int k = y; k < fin; k++) sort_join(a.v[x], c1, b.v[k], c2, sep); x++; }
            while (x < a.n && !cle_join(a.v[x], c1, b.v[y], c2, sep));
            y = fin;
        }
    }
    return erreur;
}
static int fait_paste(int ac, char **av)
{
    int serie = 0, i = 1; const char *d = "\t";
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "-s")) serie = 1;
        else if (av[i][1] == 'd') d = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        else { dprintf(2, "usage: paste [-s] [-d liste] fichier...\n"); return 2; }
    }
    char sep[32]; int ns = 0;
    for (; *d && ns < 32; d++) {
        if (*d == '\\' && d[1]) { d++; sep[ns++] = *d == 'n' ? '\n' : *d == 't' ? '\t' : *d == '0' ? 0 : *d; }
        else sep[ns++] = *d;
    }
    int n = ac - i; FILE *f[16]; char *l = NULL; size_t cap = 0;
    if (n < 1 || n > 16) { dprintf(2, "paste: de 1 a 16 fichiers\n"); return 2; }
    for (int k = 0; k < n; k++) f[k] = ouvre(av[i + k]);
#define SEP(k) do { if (ns && sep[(k) % ns]) putchar(sep[(k) % ns]); } while (0)
    if (serie) {
        for (int k = 0; k < n; k++) {
            for (int j = 0; f[k] && ligne_de(f[k], &l, &cap); j++) { if (j) SEP(j - 1); fputs(l, stdout); }
            putchar('\n');
        }
        return erreur;
    }
    for (;;) {
        static char *tenu[16]; int reste = 0;
        for (int k = 0; k < n; k++) {
            free(tenu[k]); tenu[k] = NULL;
            if (f[k] && ligne_de(f[k], &l, &cap)) tenu[k] = strdup(l), reste = 1;
        }
        if (!reste) break;
        for (int k = 0; k < n; k++) { if (k) SEP(k - 1); if (tenu[k]) fputs(tenu[k], stdout); }
        putchar('\n');
    }
#undef SEP
    return erreur;
}
static int fait_split(int ac, char **av)
{
    long lignes = 1000, octets = 0; int largeur = 2, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char o = av[i][1]; const char *v = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        if (o == 'l') lignes = atol(v); else if (o == 'b') octets = taille_de(v); else if (o == 'a') largeur = atoi(v);
        else { dprintf(2, "usage: split [-l n | -b n] [-a n] [fichier [prefixe]]\n"); return 2; }
    }
    if (lignes < 1 || octets < 0 || largeur < 1 || largeur > 8) { dprintf(2, "split: nombre invalide\n"); return 2; }
    FILE *f = ouvre(i < ac ? av[i] : NULL);
    const char *prefixe = i + 1 < ac ? av[i + 1] : "x";
    if (!f) return 1;
    FILE *s = NULL; long num = 0, dans = 0; int c;
    while ((c = fgetc(f)) != EOF) {
        if (!s) {
            char nom[PATH_MAX]; size_t p = strlen(prefixe);
            if (p + largeur >= sizeof nom) return 1;
            strcpy(nom, prefixe);
            long v = num++;
            for (int k = largeur - 1; k >= 0; k--, v /= 26) nom[p + k] = 'a' + v % 26;
            nom[p + largeur] = 0;
            if (v) { dprintf(2, "split: trop de morceaux\n"); return 1; }
            if (!(s = fopen(nom, "w"))) { echec(nom); return 1; }
        }
        fputc(c, s);
        if (octets ? ++dans == octets : c == '\n' && ++dans == lignes) { fclose(s); s = NULL; dans = 0; }
    }
    if (s) fclose(s);
    return erreur;
}
static void plage(int a, int b) { if (a == b) printf("%d", a); else printf("%d,%d", a, b); }
static int fait_diff(int ac, char **av)
{
    if (ac != 3) { dprintf(2, "usage: diff fichier1 fichier2\n"); return 2; }
    struct lignes a = { 0 }, b = { 0 };
    lit_tout(&a, 2, av, 1); lit_tout(&b, 3, av, 2);
    if (erreur) return 2;
    int d = 0, fa = a.n, fb = b.n;
    while (d < fa && d < fb && !strcmp(a.v[d], b.v[d])) d++;
    while (fa > d && fb > d && !strcmp(a.v[fa - 1], b.v[fb - 1])) fa--, fb--;
    int n = fa - d, m = fb - d;
    if (!n && !m) return 0;
    if ((long)(n + 1) * (m + 1) > 4000000) { dprintf(2, "diff: fichiers trop differents pour cette version\n"); return 2; }
    int *t = calloc((size_t)(n + 1) * (m + 1), sizeof *t);       /* plus longue sous-suite commune */
    if (!t) { echec("diff"); return 2; }
#define T(i, j) t[(long)(i) * (m + 1) + (j)]
    for (int x = n - 1; x >= 0; x--) for (int y = m - 1; y >= 0; y--)
        T(x, y) = !strcmp(a.v[d + x], b.v[d + y]) ? T(x + 1, y + 1) + 1 : T(x + 1, y) >= T(x, y + 1) ? T(x + 1, y) : T(x, y + 1);
    for (int x = 0, y = 0; x < n || y < m; ) {
        if (x < n && y < m && !strcmp(a.v[d + x], b.v[d + y])) { x++; y++; continue; }
        int x0 = x, y0 = y;
        while (x < n || y < m) {
            if (x < n && y < m && !strcmp(a.v[d + x], b.v[d + y])) break;
            if (y >= m || (x < n && T(x + 1, y) >= T(x, y + 1))) x++; else y++;
        }
        if (x == x0) { printf("%da", d + x0); plage(d + y0 + 1, d + y); }
        else if (y == y0) { plage(d + x0 + 1, d + x); printf("d%d", d + y0); }
        else { plage(d + x0 + 1, d + x); putchar('c'); plage(d + y0 + 1, d + y); }
        putchar('\n');
        for (int k = x0; k < x; k++) printf("< %s\n", a.v[d + k]);
        if (x > x0 && y > y0) puts("---");
        for (int k = y0; k < y; k++) printf("> %s\n", b.v[d + k]);
    }
#undef T
    return 1;
}
static int fait_ps(int ac, char **av)
{
    int tous = 0, complet = 0;
    for (int i = 1; i < ac; i++) for (char *p = av[i] + (av[i][0] == '-'); *p; p++) {
        if (*p == 'e' || *p == 'A' || *p == 'a') tous = 1; else if (*p == 'f') complet = 1;
        else { dprintf(2, "usage: ps [-aAef]\n"); return 2; }
    }
    static struct procinfo v[128];
    long n = syscall(SYS_procliste, (long)v, 128, 0), hz = sysconf(_SC_CLK_TCK);
    if (n < 0) { echec("ps"); return 1; }
    int sid = 0;
    for (long i = 0; i < n; i++) if (v[i].pid == getpid()) sid = v[i].sid;
    puts(complet ? "  UID   PID  PPID     TIME CMD" : "  PID     TIME CMD");
    for (long i = 0; i < n; i++) {
        if (!tous && v[i].sid != sid) continue;
        long s = v[i].temps / (hz > 0 ? hz : 100);
        if (complet) printf("%5u %5d %5d ", v[i].uid, v[i].pid, v[i].ppid); else printf("%5d ", v[i].pid);
        printf("%02ld:%02ld:%02ld %s%s\n", s / 3600, s / 60 % 60, s % 60, v[i].nom, v[i].zombie ? " <defunct>" : "");
    }
    return 0;
}
