/* compression LZW au format .Z (compress, uncompress, zcat), codes de 9 a 16 bits.
   Les codes sont groupes par huit : a chaque changement de largeur, le groupe entame est complete. */
struct lzw_bits { FILE *f; unsigned long long acc; int n, largeur, groupe; };
static void lzw_ecrit(struct lzw_bits *b, unsigned code)
{
    b->acc |= (unsigned long long)code << b->n; b->n += b->largeur;
    while (b->n >= 8) fputc(b->acc & 255, b->f), b->acc >>= 8, b->n -= 8;
    b->groupe = (b->groupe + 1) & 7;
}
static int lzw_lit(struct lzw_bits *b)
{
    while (b->n < b->largeur) {
        int c = fgetc(b->f);
        if (c == EOF) return -1;
        b->acc |= (unsigned long long)c << b->n; b->n += 8;
    }
    int code = b->acc & ((1u << b->largeur) - 1);
    b->acc >>= b->largeur; b->n -= b->largeur;
    b->groupe = (b->groupe + 1) & 7;
    return code;
}
static void lzw_elargit_ecrit(struct lzw_bits *b) { while (b->groupe) lzw_ecrit(b, 0); b->largeur++; }
static void lzw_elargit_lit(struct lzw_bits *b) { while (b->groupe && lzw_lit(b) >= 0) {} b->largeur++; }

#define LZW_H 69001
static int lzw_comprime(FILE *e, FILE *s, int maxbits)
{
    int *cles = malloc(LZW_H * sizeof *cles); unsigned short *codes = malloc(LZW_H * sizeof *codes);
    if (!cles || !codes) { free(cles); free(codes); return -1; }
    memset(cles, 0xff, LZW_H * sizeof *cles);
    struct lzw_bits b = { s, 0, 0, 9, 0 };
    unsigned libre = 257, max = 1u << maxbits;
    fputc(0x1f, s); fputc(0x9d, s); fputc(0x80 | maxbits, s);
    int w = fgetc(e), c;
    if (w != EOF) {
        while ((c = fgetc(e)) != EOF) {
            int cle = w << 8 | c;
            unsigned h = (unsigned)cle % LZW_H;
            while (cles[h] >= 0 && cles[h] != cle) h = h + 1 == LZW_H ? 0 : h + 1;
            if (cles[h] == cle) { w = codes[h]; continue; }
            /* la largeur suit le nombre d'entrees que le decompresseur connait */
            if (libre > (1u << b.largeur) && b.largeur < maxbits) lzw_elargit_ecrit(&b);
            lzw_ecrit(&b, w);
            if (libre < max) cles[h] = cle, codes[h] = libre++;
            w = c;
        }
        if (libre > (1u << b.largeur) && b.largeur < maxbits) lzw_elargit_ecrit(&b);
        lzw_ecrit(&b, w);
        if (b.n) fputc(b.acc & 255, s);
    }
    free(cles); free(codes);
    return 0;
}
/* 0, ou -1 si l'entree n'est pas au format .Z ou est abimee */
static int lzw_decomprime(FILE *e, FILE *s)
{
    if (fgetc(e) != 0x1f || fgetc(e) != 0x9d) return -1;
    int d = fgetc(e);
    if (d == EOF) return -1;
    int maxbits = d & 31, bloc = d & 0x80;
    if (maxbits < 9 || maxbits > 16) return -1;
    unsigned max = 1u << maxbits, libre = bloc ? 257 : 256;
    unsigned short *pre = malloc(max * sizeof *pre); unsigned char *suf = malloc(max), *pile = malloc(max);
    struct lzw_bits b = { e, 0, 0, 9, 0 };
    int r = -1, vieux = -1, premier = 0, code;
    if (!pre || !suf || !pile) goto fin;
    for (;;) {
        if (libre > (1u << b.largeur) - 1 && b.largeur < maxbits) lzw_elargit_lit(&b);
        if ((code = lzw_lit(&b)) < 0) break;
        if (bloc && code == 256) {               /* remise a zero du dictionnaire */
            while (b.groupe && lzw_lit(&b) >= 0) {}
            b.largeur = 9; libre = 257; vieux = -1;
            continue;
        }
        if (vieux < 0) {
            if (code > 255) goto fin;
            fputc(premier = vieux = code, s);
            continue;
        }
        int entree = code, n = 0;
        if ((unsigned)code > libre) goto fin;
        if ((unsigned)code == libre) pile[n++] = premier, code = vieux;
        while (code >= 256) {
            if ((unsigned)n >= max - 1) goto fin;
            pile[n++] = suf[code]; code = pre[code];
        }
        pile[n++] = premier = code;
        while (n) fputc(pile[--n], s);
        if (libre < max) pre[libre] = vieux, suf[libre] = premier, libre++;
        vieux = entree;
    }
    r = 0;
fin:
    free(pre); free(suf); free(pile);
    return r;
}
