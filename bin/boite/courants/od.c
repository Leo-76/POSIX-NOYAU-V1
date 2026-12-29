/* od [-v] [-A base] [-j saut] [-N nombre] [-t types]... [-bcdosx] [fichier...] */
struct od_type { char genre; int taille; };
static int usage(const char *texte);
static void od_valeur(const unsigned char *p, struct od_type t)
{
    int l = 4 * t.taille;
    if (t.genre == 'c') {
        const char *noms = "abfnrtv", *codes = "\a\b\f\n\r\t\v", *q;
        if (!*p) printf("  \\0");
        else if ((q = strchr(codes, *p))) printf("  \\%c", noms[q - codes]);
        else if (*p >= 32 && *p < 127) printf("   %c", *p);
        else printf(" %03o", *p);
    } else if (t.genre == 'a') {
        static const char *const n[] = { "nul", "soh", "stx", "etx", "eot", "enq", "ack", "bel", "bs", "ht", "nl", "vt", "ff", "cr", "so", "si",
            "dle", "dc1", "dc2", "dc3", "dc4", "nak", "syn", "etb", "can", "em", "sub", "esc", "fs", "gs", "rs", "us", "sp" };
        unsigned c = *p & 127;
        if (c <= 32) printf(" %3s", n[c]); else if (c == 127) printf(" del"); else printf("   %c", c);
    } else if (t.genre == 'f') {
        if (t.taille == 4) { float f; memcpy(&f, p, 4); printf("%*.7e", l, f); }
        else { double d; memcpy(&d, p, 8); printf("%*.16e", l, d); }
    } else {
        unsigned long long v = 0;
        memcpy(&v, p, t.taille);                        /* machine petit-boutiste */
        if (t.genre == 'd') {
            long long s = t.taille == 8 ? (long long)v : (long long)(v << (64 - 8 * t.taille)) >> (64 - 8 * t.taille);
            printf("%*lld", l, s);
        } else if (t.genre == 'u') printf("%*llu", l, v);
        else {
            int chiffres = t.genre == 'x' ? 2 * t.taille : (8 * t.taille + 2) / 3;
            printf(t.genre == 'x' ? "%*s%0*llx" : "%*s%0*llo", l - chiffres, "", chiffres, v);
        }
    }
}
/* "x1c" ou "o2" : suite de types ; 0 si incompris */
static int od_types(const char *s, struct od_type *t, int *n)
{
    while (*s) {
        struct od_type x = { *s++, 1 };
        if (!strchr("acdfoux", x.genre) || *n == 16) return 0;
        if (x.genre != 'a' && x.genre != 'c') {
            x.taille = x.genre == 'f' ? 8 : 4;
            if (*s >= '0' && *s <= '9') x.taille = strtol(s, (char **)&s, 10);
            else if (*s == 'C' && x.genre != 'f') x.taille = 1, s++;
            else if (*s == 'S' && x.genre != 'f') x.taille = 2, s++;
            else if (*s == 'I' && x.genre != 'f') x.taille = 4, s++;
            else if (*s == 'L' && x.genre != 'f') x.taille = 8, s++;
            else if (*s == 'F' && x.genre == 'f') x.taille = 4, s++;
            else if (*s == 'D' && x.genre == 'f') x.taille = 8, s++;
            if (x.genre == 'f' ? x.taille != 4 && x.taille != 8 : x.taille != 1 && x.taille != 2 && x.taille != 4 && x.taille != 8) return 0;
        }
        t[(*n)++] = x;
    }
    return 1;
}
static void od_adresse(char base, unsigned long pos)
{
    if (base == 'd') printf("%07lu", pos);
    else if (base == 'x') printf("%06lx", pos);
    else if (base == 'o') printf("%07lo", pos);
}
static int fait_od(int ac, char **av)
{
    struct od_type t[16];
    int i = 1, n = 0, tout = 0, statut = 0;
    char base = 'o';
    unsigned long saut = 0, limite = -1UL, pos = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (const char *p = av[i] + 1; *p; p++) {
            if (strchr("AjNt", *p)) {
                const char *v = p[1] ? p + 1 : ++i < ac ? av[i] : NULL;
                if (!v) goto faux;
                if (*p == 'A') { if (!strchr("doxn", *v) || !*v) goto faux; base = *v; }
                else if (*p == 't') { if (!od_types(v, t, &n)) goto faux; }
                else {
                    char *fin;
                    unsigned long x = strtoul(v, &fin, 0);
                    if (*p == 'j') x *= *fin == 'b' ? 512 : *fin == 'k' ? 1024 : *fin == 'm' ? 1048576 : 1;
                    if (*p == 'j') saut = x; else limite = x;
                }
                break;
            }
            if (*p == 'v') { tout = 1; continue; }
            const char *court = *p == 'b' ? "o1" : *p == 'c' ? "c" : *p == 'd' ? "u2" : *p == 'o' ? "o2" : *p == 's' ? "d2" : *p == 'x' ? "x2" : NULL;
            if (!court || !od_types(court, t, &n)) goto faux;
        }
    }
    /* [+]position[.][b] apres les fichiers (XSI), sans -A -j -N ni -t */
    int ancien = 1;
    for (int k = 1; k < i; k++) if (av[k][0] == '-' && strpbrk(av[k] + 1, "AjNtv")) ancien = 0;
    if (ancien && i < ac && ac - i <= 2 && (av[ac - 1][0] == '+' || (ac - i == 2 && isdigit((unsigned char)av[ac - 1][0])))) {
        const char *d = av[ac - 1] + (av[ac - 1][0] == '+');
        size_t l = strlen(d);
        int blocs = l && d[l - 1] == 'b'; if (blocs) l--;
        int decimal = l && d[l - 1] == '.'; if (decimal) l--;
        unsigned long v = 0;
        for (size_t k = 0; k < l; k++) {
            unsigned c = d[k] - '0';
            if (c >= (decimal ? 10u : 8u)) goto faux;
            v = v * (decimal ? 10 : 8) + c;
        }
        if (!l) goto faux;
        saut = v * (blocs ? 512 : 1); if (decimal) base = 'd';
        ac--;
    }
    if (!n) od_types("o2", t, &n);
    unsigned char b[17], avant[16];
    size_t k = 0, premier = 1;
    int repete = 0;
    for (;;) {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        if (!f) statut = 1;
        int c;
        while (f && limite && (c = getc(f)) != EOF) {
            if (saut) { saut--; pos++; continue; }
            b[k++] = c;
            limite--;
            if (k < 16) continue;
            if (!tout && !premier && !memcmp(b, avant, 16)) {
                if (!repete) puts("*");
                repete = 1;
            } else {
                for (int j = 0; j < n; j++) {
                    if (j) printf("%*s", base == 'n' ? 0 : base == 'x' ? 6 : 7, ""); else od_adresse(base, pos);
                    for (int q = 0; q < 16; q += t[j].taille) od_valeur(b + q, t[j]);
                    putchar('\n');
                }
                repete = 0;
            }
            memcpy(avant, b, 16);
            premier = 0; pos += 16; k = 0;
        }
        ferme(f);
        if (++i >= ac || !limite) break;
    }
    if (saut) { dprintf(2, "od: saut au-dela de la fin\n"); return 1; }
    if (k) {
        memset(b + k, 0, sizeof b - k);
        for (int j = 0; j < n; j++) {
            if (j) printf("%*s", base == 'n' ? 0 : base == 'x' ? 6 : 7, ""); else od_adresse(base, pos);
            for (size_t q = 0; q < k; q += t[j].taille) od_valeur(b + q, t[j]);
            putchar('\n');
        }
        pos += k;
    }
    if (base != 'n') { od_adresse(base, pos); putchar('\n'); }
    return statut;
faux:
    return usage("od [-v] [-A d|o|x|n] [-j saut] [-N nombre] [-t type]... [-bcdosx] [fichier...]");
}
