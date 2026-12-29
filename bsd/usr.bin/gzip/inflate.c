/* decompression : les trois sortes de blocs, codes de Huffman canoniques lus bit a bit */
#include "deflate.h"

#define FEN 32768

static int (*lire)(void);
static unsigned tampon;
static int reste, faux;
static unsigned char f[FEN];
static unsigned pos;
static unsigned long total;
static int ecriture_ratee;

static unsigned bit(void)
{
    if (!reste) {
        int c = lire();
        if (c < 0) { faux = 1; return 0; }
        tampon = c; reste = 8;
    }
    unsigned b = tampon & 1;
    tampon >>= 1; reste--;
    return b;
}
static unsigned lit(int n) { unsigned v = 0; for (int i = 0; i < n; i++) v |= bit() << i; return v; }

static void pose(int c)
{
    f[pos++] = c; total++;
    if (pos == FEN) { if (gz_sortie(f, FEN)) ecriture_ratee = 1; pos = 0; }
}

struct arbre { short compte[16], sym[288]; };

/* 0 si les longueurs forment un code utilisable */
static int construit(struct arbre *a, const unsigned char *lon, int n)
{
    int depart[16];
    for (int b = 0; b < 16; b++) a->compte[b] = 0;
    for (int i = 0; i < n; i++) a->compte[lon[i]]++;
    int libre = 1;
    for (int b = 1; b < 16; b++) {
        libre = 2 * libre - a->compte[b];
        if (libre < 0) return -1;                    /* trop de codes */
    }
    if (libre > 0 && n - a->compte[0] > 1) return -1; /* incomplet, sauf un code unique */
    depart[1] = 0;
    for (int b = 1; b < 15; b++) depart[b + 1] = depart[b] + a->compte[b];
    for (int i = 0; i < n; i++) if (lon[i]) a->sym[depart[lon[i]]++] = i;
    return 0;
}

static int decode(const struct arbre *a)
{
    int code = 0, premier = 0, rang = 0;
    for (int b = 1; b < 16; b++) {
        code |= bit();
        int n = a->compte[b];
        if (code - premier < n) return a->sym[rang + code - premier];
        rang += n;
        premier = (premier + n) << 1;
        code <<= 1;
    }
    return -1;
}

static int codes(const struct arbre *al, const struct arbre *ad)
{
    static const unsigned short lbase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83,
        99, 115, 131, 163, 195, 227, 258 };
    static const unsigned char lsup[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const unsigned short dbase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769,
        1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const unsigned char dsup[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11,
        12, 12, 13, 13 };
    for (;;) {
        int s = decode(al);
        if (faux || s < 0 || s > 285) return -1;
        if (s < 256) pose(s);
        else if (s == 256) return 0;
        else {
            s -= 257;
            int l = lbase[s] + lit(lsup[s]), d = decode(ad);
            if (faux || d < 0 || d > 29) return -1;
            unsigned dist = dbase[d] + lit(dsup[d]);
            if (faux || dist > total || dist > FEN) return -1;
            while (l--) pose(f[(pos + FEN - dist) % FEN]);
        }
        if (ecriture_ratee) return -2;
    }
}

static int dynamique(struct arbre *al, struct arbre *ad)
{
    static const unsigned char ordre[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    static unsigned char lon[320];
    static struct arbre ac;
    int hl = lit(5) + 257, hd = lit(5) + 1, hc = lit(4) + 4;
    if (faux || hl > 286 || hd > 30) return -1;
    for (int i = 0; i < 19; i++) lon[i] = 0;
    for (int i = 0; i < hc; i++) lon[ordre[i]] = lit(3);
    if (construit(&ac, lon, 19)) return -1;
    for (int i = 0; i < hl + hd; ) {
        int s = decode(&ac), k, v = 0;
        if (faux || s < 0) return -1;
        if (s < 16) { lon[i++] = s; continue; }
        if (s == 16) { if (!i) return -1; v = lon[i - 1]; k = 3 + lit(2); }
        else if (s == 17) k = 3 + lit(3);
        else k = 11 + lit(7);
        if (i + k > hl + hd) return -1;
        while (k--) lon[i++] = v;
    }
    if (!lon[256]) return -1;
    return construit(al, lon, hl) || construit(ad, lon + hl, hd) ? -1 : 0;
}

int inflate_flux(int (*octet)(void))
{
    static struct arbre al, ad;
    static unsigned char lon[288];
    lire = octet;
    tampon = reste = faux = pos = ecriture_ratee = 0;
    total = 0;
    int final, r = 0;
    do {
        final = bit();
        int type = lit(2);
        if (faux) return -1;
        if (type == 0) {
            reste = 0;                              /* aligne sur l'octet */
            unsigned n = lit(16), c = lit(16);
            if (faux || (n ^ 0xFFFF) != c) return -1;
            while (n--) { unsigned v = lit(8); if (faux) return -1; pose(v); }
        } else if (type == 1) {
            for (int i = 0; i < 288; i++) lon[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            construit(&al, lon, 288);
            for (int i = 0; i < 32; i++) lon[i] = 5;
            construit(&ad, lon, 32);
            r = codes(&al, &ad);
        } else if (type == 2) {
            r = dynamique(&al, &ad) ? -1 : codes(&al, &ad);
        } else return -1;
    } while (!r && !final);
    if (!r && pos && gz_sortie(f, pos)) r = -2;
    return ecriture_ratee ? -2 : r;
}
