static long taille_de(const char *s)
{
    char *fin; long v = strtol(s, &fin, 10);
    if (*fin == 'k') v *= 1024, fin++; else if (*fin == 'b') v *= 512, fin++; else if (*fin == 'm') v *= 1024 * 1024, fin++;
    return *fin ? -1 : v;
}
/* dd [operande...] : if of ibs obs bs cbs skip seek count conv */
enum { DD_ASCII = 1, DD_EBCDIC = 2, DD_IBM = 4, DD_BLOCK = 8, DD_UNBLOCK = 16, DD_LCASE = 32, DD_UCASE = 64,
       DD_SWAB = 128, DD_NOERROR = 256, DD_NOTRUNC = 512, DD_SYNC = 1024 };
static volatile int dd_arret;
static void dd_signal(int s) { dd_arret = s; }
/* taille : nombre avec suffixe k, b ou m, produits separes par x */
static long dd_taille(const char *s)
{
    long v = 1;
    for (;;) {
        char *f; long n = strtol(s, &f, 10);
        if (f == s || n < 0) return -1;
        if (*f == 'k') n *= 1024, f++; else if (*f == 'b') n *= 512, f++; else if (*f == 'm') n *= 1024 * 1024, f++;
        v *= n;
        if (*f != 'x') return *f ? -1 : v;
        s = f + 1;
    }
}
/* EBCDIC (page 037) pour les codes ASCII 0 a 127 */
static const unsigned char dd_ebcdic[128] = {
    0, 1, 2, 3, 55, 45, 46, 47, 22, 5, 37, 11, 12, 13, 14, 15, 16, 17, 18, 19, 60, 61, 50, 38, 24, 25, 63, 39, 28, 29, 30, 31,
    64, 90, 127, 123, 91, 108, 80, 125, 77, 93, 92, 78, 107, 96, 75, 97, 240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 122, 94, 76, 126, 110, 111,
    124, 193, 194, 195, 196, 197, 198, 199, 200, 201, 209, 210, 211, 212, 213, 214, 215, 216, 217, 226, 227, 228, 229, 230, 231, 232, 233, 186, 224, 187, 176, 109,
    121, 129, 130, 131, 132, 133, 134, 135, 136, 137, 145, 146, 147, 148, 149, 150, 151, 152, 153, 162, 163, 164, 165, 166, 167, 168, 169, 192, 79, 208, 161, 7 };
struct dd { int s; char *sortie; long obs, plein_o; long plein_s, partiel_s; };
static void dd_vide(struct dd *d, const char *p, long n)
{
    if (write(d->s, p, n) != n) { echec("ecriture"); dd_arret = -1; return; }
    if (n == d->obs) d->plein_s++; else d->partiel_s++;
}
static void dd_sort(struct dd *d, const char *p, long n)
{
    while (n > 0 && dd_arret >= 0) {
        long k = d->obs - d->plein_o < n ? d->obs - d->plein_o : n;
        memcpy(d->sortie + d->plein_o, p, k);
        d->plein_o += k; p += k; n -= k;
        if (d->plein_o == d->obs) { dd_vide(d, d->sortie, d->obs); d->plein_o = 0; }
    }
}
static int fait_dd(int ac, char **av)
{
    static const struct { const char *nom; int v; } convs[] = { { "ascii", DD_ASCII | DD_UNBLOCK }, { "ebcdic", DD_EBCDIC | DD_BLOCK },
        { "ibm", DD_IBM | DD_BLOCK }, { "block", DD_BLOCK }, { "unblock", DD_UNBLOCK }, { "lcase", DD_LCASE }, { "ucase", DD_UCASE },
        { "swab", DD_SWAB }, { "noerror", DD_NOERROR }, { "notrunc", DD_NOTRUNC }, { "sync", DD_SYNC } };
    const char *si = NULL, *of = NULL; long bs = 0, ibs = 512, obs = 512, cbs = 0, nb = -1, saute = 0, place = 0; int conv = 0;
    for (int i = 1; i < ac; i++) {
        char *a = av[i];
        if (!strncmp(a, "if=", 3)) si = a + 3;
        else if (!strncmp(a, "of=", 3)) of = a + 3;
        else if (!strncmp(a, "bs=", 3)) { if ((bs = dd_taille(a + 3)) <= 0) goto nombre; }
        else if (!strncmp(a, "ibs=", 4)) ibs = dd_taille(a + 4);
        else if (!strncmp(a, "obs=", 4)) obs = dd_taille(a + 4);
        else if (!strncmp(a, "cbs=", 4)) cbs = dd_taille(a + 4);
        else if (!strncmp(a, "count=", 6)) { if ((nb = dd_taille(a + 6)) < 0) goto nombre; }
        else if (!strncmp(a, "skip=", 5)) saute = dd_taille(a + 5);
        else if (!strncmp(a, "seek=", 5)) place = dd_taille(a + 5);
        else if (!strncmp(a, "conv=", 5)) {
            for (const char *c = a + 5; *c;) {
                size_t l = strcspn(c, ","), k = 0, n = sizeof convs / sizeof *convs;
                while (k < n && (strlen(convs[k].nom) != l || strncmp(c, convs[k].nom, l))) k++;
                if (k == n) { dprintf(2, "dd: conversion inconnue : %s\n", c); return 2; }
                conv |= convs[k].v;
                c += l; if (*c) c++;
            }
        } else { dprintf(2, "dd: operande non pris en charge : %s\n", a); return 2; }
    }
    int direct = bs && !(conv & ~(DD_NOERROR | DD_NOTRUNC | DD_SYNC));      /* bs= sans conversion : bloc pour bloc */
    if (bs) ibs = obs = bs;
    if (ibs <= 0 || ibs > 1 << 20 || obs <= 0 || obs > 1 << 20 || cbs < 0 || cbs > 1 << 20 || saute < 0 || place < 0) goto nombre;
    if (!cbs) conv &= ~(DD_BLOCK | DD_UNBLOCK);
    int e = si ? open(si, O_RDONLY) : 0;
    if (e < 0) { echec(si); return 1; }
    struct dd d = { .s = of ? open(of, O_WRONLY | O_CREAT, 0666) : 1, .obs = obs };
    if (d.s < 0) { echec(of); return 1; }
    char *b = malloc(ibs), *enr = malloc(cbs + 1); d.sortie = malloc(obs);
    if (!b || !enr || !d.sortie) { echec("dd"); return 1; }
    /* un fichier ou un disque : on saute directement ; un tube ou un terminal se lit jusque la */
    struct stat st;
    int direct_saut = saute && !fstat(e, &st) && (S_ISREG(st.st_mode) || S_ISBLK(st.st_mode) || (S_ISCHR(st.st_mode) && !isatty(e)))
        && lseek(e, saute * ibs, SEEK_CUR) >= 0;
    if (!direct_saut) for (long k = 0; k < saute; k++) if (read(e, b, ibs) <= 0) break;
    if (of) {
        if (place && lseek(d.s, place * obs, SEEK_SET) < 0) { echec(of); return 1; }
        if (!(conv & DD_NOTRUNC) && ftruncate(d.s, place * obs)) { echec(of); return 1; }
    }
    struct sigaction sa, ancien;
    memset(&sa, 0, sizeof sa); sa.sa_handler = dd_signal;
    sigaction(SIGINT, NULL, &ancien);
    if (ancien.sa_handler != SIG_IGN) sigaction(SIGINT, &sa, NULL);
    long plein = 0, partiel = 0, tronques = 0, dans = 0; int coupe = 0; ssize_t r = 0;
    while (!dd_arret && (nb < 0 || plein + partiel < nb)) {
        r = read(e, b, ibs);
        if (r < 0) {
            if (dd_arret) break;
            echec("lecture");
            if (!(conv & DD_NOERROR)) break;
            lseek(e, ibs, SEEK_CUR);
            if (!(conv & DD_SYNC)) continue;
            r = 0; partiel++;
        } else if (!r) break;
        else if (r == ibs) plein++; else partiel++;
        if (r < ibs && (conv & DD_SYNC)) { memset(b + r, conv & (DD_BLOCK | DD_UNBLOCK) ? ' ' : 0, ibs - r); r = ibs; }
        if (direct) { dd_vide(&d, b, r); continue; }
        if (conv & DD_SWAB) for (long k = 0; k + 1 < r; k += 2) { char t = b[k]; b[k] = b[k + 1]; b[k + 1] = t; }
        for (long k = 0; k < r; k++) {
            unsigned char c = b[k];
            if (conv & DD_ASCII) {                  /* vers l'ASCII avant toute autre conversion */
                int x = 0; while (x < 128 && dd_ebcdic[x] != c) x++;
                c = x < 128 ? x : '?';
            }
            if (conv & DD_LCASE) c = tolower(c);
            if (conv & DD_UCASE) c = toupper(c);
            b[k] = c;
        }
        for (long k = 0; k < r; k++) {
            unsigned char c = b[k];
#define DD_EBC(x) (conv & (DD_EBCDIC | DD_IBM) ? (conv & DD_IBM && (x) == '!' ? 0x5a : conv & DD_IBM && (x) == '^' ? 0x5f : conv & DD_IBM && (x) == '[' ? 0xad : conv & DD_IBM && (x) == ']' ? 0xbd : (x) < 128 ? dd_ebcdic[x] : 0x6f) : (x))
            if (conv & DD_BLOCK) {                  /* lignes vers enregistrements de cbs octets */
                if (c == '\n') {
                    while (dans < cbs) { char esp = DD_EBC(' '); dd_sort(&d, &esp, 1); dans++; }
                    dans = 0; coupe = 0;
                } else if (dans < cbs) { char x = DD_EBC(c); dd_sort(&d, &x, 1); dans++; }
                else if (!coupe) coupe = 1, tronques++;
            } else if (conv & DD_UNBLOCK) {         /* enregistrements vers lignes, sans les espaces de fin */
                enr[dans++] = c;
                if (dans == cbs) {
                    while (dans && enr[dans - 1] == ' ') dans--;
                    dd_sort(&d, enr, dans); dd_sort(&d, "\n", 1); dans = 0;
                }
            } else { char x = DD_EBC(c); dd_sort(&d, &x, 1); }
        }
    }
    if (dans && (conv & DD_BLOCK)) while (dans++ < cbs) { char esp = DD_EBC(' '); dd_sort(&d, &esp, 1); }
    else if (dans && (conv & DD_UNBLOCK)) { while (dans && enr[dans - 1] == ' ') dans--; dd_sort(&d, enr, dans); dd_sort(&d, "\n", 1); }
    if (d.plein_o && dd_arret >= 0) dd_vide(&d, d.sortie, d.plein_o);
    dprintf(2, "%ld+%ld records in\n%ld+%ld records out\n", plein, partiel, d.plein_s, d.partiel_s);
    if (tronques) dprintf(2, "%ld truncated record%s\n", tronques, tronques > 1 ? "s" : "");
    if (dd_arret > 0) { signal(SIGINT, SIG_DFL); raise(SIGINT); }
    return erreur;
nombre:
    dprintf(2, "dd: nombre invalide\n");
    return 2;
}
