/* compression : recherche de repetitions dans les 32 Ko precedents (chaines de hachage, choix
   differe d'un octet), puis blocs a codes de Huffman dynamiques, fixes ou copies telles quelles,
   selon le plus court. */
#include "deflate.h"

#define FEN 32768
#define MIN 3
#define MAX 258
#define JETONS 16384
#define BRUT 60000
#define NH 32768

static unsigned char t[2 * FEN + MAX + 8], brut[BRUT + MAX];
static int tete[NH], lien[FEN];
static unsigned short jl[JETONS], jd[JETONS];   /* octet ou longueur ; distance, 0 pour un octet */
static int nj, nb;
static unsigned long bits;
static int nbits, erreur;
static unsigned char sortie[4096];
static int ns;

static void vide(void) { if (ns && gz_sortie(sortie, ns)) erreur = 1; ns = 0; }
static void octet(int c) { sortie[ns++] = c; if (ns == sizeof sortie) vide(); }
static void emet(unsigned v, int n)              /* bits de poids faible d'abord */
{
    bits |= (unsigned long)v << nbits;
    nbits += n;
    while (nbits >= 8) octet(bits & 255), bits >>= 8, nbits -= 8;
}

static const unsigned short lbase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99,
    115, 131, 163, 195, 227, 258 };
static const unsigned char lsup[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
static const unsigned short dbase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025,
    1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
static const unsigned char dsup[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
static const unsigned char ordre[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };

static int code_long(int l) { int c = 28; while (lbase[c] > l) c--; return c; }
static int code_dist(int d) { int c = 29; while (dbase[c] > d) c--; return c; }

/* longueurs de code d'apres les frequences, au plus « limite » bits */
static void longueurs(const unsigned *freq, int n, int limite, unsigned char *lon)
{
    static unsigned f[288], poids[576];
    static int pere[576], actif[288];
    for (int i = 0; i < n; i++) f[i] = freq[i];
    for (;;) {
        int na = 0, nn = n, profond = 0;
        for (int i = 0; i < n; i++) { lon[i] = 0; poids[i] = f[i]; if (f[i]) actif[na++] = i; }
        if (na == 0) return;
        if (na == 1) { lon[actif[0]] = 1; return; }
        while (na > 1) {
            int a = 0, b = 1;
            if (poids[actif[b]] < poids[actif[a]]) a = 1, b = 0;
            for (int i = 2; i < na; i++) {
                if (poids[actif[i]] < poids[actif[a]]) b = a, a = i;
                else if (poids[actif[i]] < poids[actif[b]]) b = i;
            }
            poids[nn] = poids[actif[a]] + poids[actif[b]];
            pere[actif[a]] = pere[actif[b]] = nn;
            actif[a] = nn++;
            actif[b] = actif[--na];
        }
        for (int i = 0; i < n; i++) {
            if (!f[i]) continue;
            int p = 0;
            for (int x = i; x != nn - 1; x = pere[x]) p++;
            lon[i] = p;
            if (p > profond) profond = p;
        }
        if (profond <= limite) return;
        for (int i = 0; i < n; i++) if (f[i]) f[i] = (f[i] + 1) / 2;    /* aplatir et recommencer */
    }
}

/* codes canoniques, deja retournes pour l'emission */
static void codes(const unsigned char *lon, int n, unsigned short *code)
{
    int compte[16] = { 0 }, suivant[16];
    for (int i = 0; i < n; i++) compte[lon[i]]++;
    int c = 0;
    compte[0] = 0;
    for (int b = 1; b < 16; b++) c = (c + compte[b - 1]) << 1, suivant[b] = c;
    for (int i = 0; i < n; i++) {
        if (!lon[i]) continue;
        int v = suivant[lon[i]]++, r = 0;
        for (int b = 0; b < lon[i]; b++) r = r << 1 | (v >> b & 1);
        code[i] = r;
    }
}

static void jetons(const unsigned short *cl, const unsigned char *ll, const unsigned short *cd, const unsigned char *ld)
{
    for (int i = 0; i < nj; i++) {
        if (!jd[i]) { emet(cl[jl[i]], ll[jl[i]]); continue; }
        int c = code_long(jl[i]), d = code_dist(jd[i]);
        emet(cl[257 + c], ll[257 + c]);
        emet(jl[i] - lbase[c], lsup[c]);
        emet(cd[d], ld[d]);
        emet(jd[i] - dbase[d], dsup[d]);
    }
    emet(cl[256], ll[256]);
}

static void bloc(int final)
{
    static unsigned fl[288], fd[30], fc[19];
    static unsigned char ll[288], ld[30], lc[19], fll[288], fld[30], suite[320], rle[320], val[320];
    static unsigned short cl[288], cd[30], cc[19];
    unsigned long sup = 0;
    for (int i = 0; i < 288; i++) fl[i] = 0;
    for (int i = 0; i < 30; i++) fd[i] = 0;
    for (int i = 0; i < 19; i++) fc[i] = 0;
    for (int i = 0; i < nj; i++) {
        if (!jd[i]) { fl[jl[i]]++; continue; }
        int c = code_long(jl[i]), d = code_dist(jd[i]);
        fl[257 + c]++; fd[d]++;
        sup += lsup[c] + dsup[d];
    }
    fl[256]++;
    /* deux codes au moins par arbre : certains decompresseurs l'exigent */
    if (!fd[0]) fd[0] = 1;
    if (!fd[1]) fd[1] = 1;
    if (!fl[0]) fl[0] = 1;
    longueurs(fl, 286, 15, ll);
    longueurs(fd, 30, 15, ld);
    int hl = 286, hd = 30;
    while (hl > 257 && !ll[hl - 1]) hl--;
    while (hd > 1 && !ld[hd - 1]) hd--;
    /* les longueurs, avec les repetitions abregees (symboles 16, 17, 18) */
    for (int i = 0; i < hl; i++) suite[i] = ll[i];
    for (int i = 0; i < hd; i++) suite[hl + i] = ld[i];
    int n = hl + hd, nr = 0;
    for (int i = 0; i < n; ) {
        int k = 1;
        while (i + k < n && suite[i + k] == suite[i]) k++;
        if (!suite[i] && k >= 3) {
            if (k > 138) k = 138;
            rle[nr] = k < 11 ? 17 : 18; val[nr++] = k < 11 ? k - 3 : k - 11;
        } else if (i && suite[i] == suite[i - 1] && k >= 3) {
            if (k > 6) k = 6;
            rle[nr] = 16; val[nr++] = k - 3;
        } else { rle[nr++] = suite[i]; k = 1; }
        i += k;
    }
    for (int i = 0; i < nr; i++) fc[rle[i]]++;
    longueurs(fc, 19, 7, lc);
    int hc = 19;
    while (hc > 4 && !lc[ordre[hc - 1]]) hc--;
    for (int i = 0; i < 288; i++) fll[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
    for (int i = 0; i < 30; i++) fld[i] = 5;
    unsigned long dyn = 14 + 3 * hc + sup, fixe = sup, stocke = 8UL * nb + 40;
    for (int i = 0; i < nr; i++) dyn += lc[rle[i]] + (rle[i] == 16 ? 2 : rle[i] == 17 ? 3 : rle[i] == 18 ? 7 : 0);
    for (int i = 0; i < 286; i++) {
        unsigned reel = fl[i];
        dyn += (unsigned long)reel * ll[i]; fixe += (unsigned long)reel * fll[i];
    }
    for (int i = 0; i < 30; i++) dyn += (unsigned long)fd[i] * ld[i], fixe += fd[i] * 5UL;

    if (stocke < dyn && stocke < fixe) {
        emet(final, 1); emet(0, 2);
        if (nbits) emet(0, 8 - nbits);
        emet(nb, 16); emet(~nb & 0xFFFF, 16);
        for (int i = 0; i < nb; i++) emet(brut[i], 8);
    } else if (fixe <= dyn) {
        emet(final, 1); emet(1, 2);
        codes(fll, 288, cl); codes(fld, 30, cd);
        jetons(cl, fll, cd, fld);
    } else {
        emet(final, 1); emet(2, 2);
        codes(ll, 286, cl); codes(ld, 30, cd); codes(lc, 19, cc);
        emet(hl - 257, 5); emet(hd - 1, 5); emet(hc - 4, 4);
        for (int i = 0; i < hc; i++) emet(lc[ordre[i]], 3);
        for (int i = 0; i < nr; i++) {
            emet(cc[rle[i]], lc[rle[i]]);
            if (rle[i] >= 16) emet(val[i], rle[i] == 16 ? 2 : rle[i] == 17 ? 3 : 7);
        }
        jetons(cl, ll, cd, ld);
    }
    nj = nb = 0;
}

static int hache(const unsigned char *p) { return ((p[0] << 10) ^ (p[1] << 5) ^ p[2]) & (NH - 1); }
static void insere(int p) { int h = hache(t + p); lien[p & (FEN - 1)] = tete[h]; tete[h] = p; }

/* la plus longue repetition a la position p, parmi les octets jusqu'a fin */
static int cherche(int p, int fin, int essais, int *dist)
{
    int meilleur = MIN - 1, max = fin - p < MAX ? fin - p : MAX;
    if (max < MIN) return 0;
    for (int q = tete[hache(t + p)]; q >= 0 && p - q <= FEN - 1 && essais--; ) {
        int l = 0;
        while (l < max && t[q + l] == t[p + l]) l++;
        if (l > meilleur) { meilleur = l; *dist = p - q; if (l == max) break; }
        int avant = lien[q & (FEN - 1)];
        if (avant >= q) break;
        q = avant;
    }
    return meilleur >= MIN ? meilleur : 0;
}

int deflate_flux(int niveau)
{
    static const int chaines[10] = { 4, 4, 8, 16, 32, 64, 128, 256, 1024, 4096 };
    int essais = chaines[niveau], differe = niveau >= 4;
    int p = 0, fin = 0, plus = 1;
    for (int i = 0; i < NH; i++) tete[i] = -1;
    nj = nb = ns = nbits = erreur = 0;
    bits = 0;
    for (;;) {
        /* garder de quoi chercher une repetition entiere */
        while (plus && fin - p < MAX + 1) {
            if (p >= 2 * FEN - MAX) {                 /* glisser la fenetre */
                for (int i = 0; i < fin - FEN; i++) t[i] = t[i + FEN];
                p -= FEN; fin -= FEN;
                for (int i = 0; i < NH; i++) tete[i] = tete[i] >= FEN ? tete[i] - FEN : -1;
                for (int i = 0; i < FEN; i++) lien[i] = lien[i] >= FEN ? lien[i] - FEN : -1;
            }
            long k = gz_entree(t + fin, 2 * FEN + MAX - fin);
            if (k < 0) return -1;
            if (!k) plus = 0;
            fin += k;
        }
        if (p >= fin) break;
        int d = 0, l = cherche(p, fin, essais, &d);
        if (p + MIN <= fin) insere(p);
        if (l && differe && l < 64 && p + 1 < fin) {
            int d2 = 0;
            if (cherche(p + 1, fin, essais, &d2) > l) l = 0;      /* mieux un octet plus loin */
        }
        if (l) {
            jl[nj] = l; jd[nj++] = d;
            for (int i = 0; i < l; i++) {
                brut[nb++] = t[p + i];
                if (i && p + i + MIN <= fin) insere(p + i);
            }
            p += l;
        } else {
            jl[nj] = t[p]; jd[nj++] = 0;
            brut[nb++] = t[p++];
        }
        if (nj == JETONS || nb >= BRUT) bloc(0);
        if (erreur) return -1;
    }
    bloc(1);
    if (nbits) emet(0, 8 - nbits);
    vide();
    return erreur ? -1 : 0;
}
