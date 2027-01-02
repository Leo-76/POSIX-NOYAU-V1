/* Courbe 25519 : X25519 (RFC 7748, echange de cles) et Ed25519 (RFC 8032, signature). Ecrit pour ce systeme,
   a but pedagogique : non audite. Les constantes de la courbe (d, racine de -1, point de base) sont
   recalculees a partir de leur definition. */
#include <crypto.h>
#include <string.h>

typedef uint64_t fe[5];                     /* un element modulo 2^255-19, en cinq tranches de 51 bits */
typedef unsigned __int128 u128;
#define M51 ((1ULL << 51) - 1)

static void fe_nombre(fe r, uint64_t v) { r[0] = v; r[1] = r[2] = r[3] = r[4] = 0; }
static void fe_copie(fe r, const fe a) { for (int i = 0; i < 5; i++) r[i] = a[i]; }
static void fe_retenue(fe r)
{
    for (int i = 0; i < 4; i++) { r[i + 1] += r[i] >> 51; r[i] &= M51; }
    r[0] += 19 * (r[4] >> 51); r[4] &= M51;
}
static void fe_plus(fe r, const fe a, const fe b) { for (int i = 0; i < 5; i++) r[i] = a[i] + b[i]; fe_retenue(r); }
static void fe_moins(fe r, const fe a, const fe b)
{
    r[0] = a[0] + 0xFFFFFFFFFFFDAULL - b[0];          /* on ajoute 2p pour rester positif */
    for (int i = 1; i < 5; i++) r[i] = a[i] + 0xFFFFFFFFFFFFEULL - b[i];
    fe_retenue(r);
}
static void fe_fois(fe r, const fe a, const fe b)
{
    u128 t[5] = { 0 };
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            t[(i + j) % 5] += (u128)a[i] * b[j] * (i + j >= 5 ? 19 : 1);
    for (int i = 0; i < 4; i++) { t[i + 1] += (uint64_t)(t[i] >> 51); r[i] = (uint64_t)t[i] & M51; }
    r[4] = (uint64_t)t[4] & M51;
    r[0] += 19 * (uint64_t)(t[4] >> 51);
    fe_retenue(r);
}
/* a^e, ou e (public) est 'bas', puis trente fois 0xff, puis 'haut' */
static void fe_puissance(fe r, const fe a, unsigned char bas, unsigned char haut)
{
    fe x, b;
    fe_copie(b, a); fe_nombre(x, 1);
    for (int i = 255; i >= 0; i--) {
        unsigned char o = i < 8 ? bas : i >= 248 ? haut : 0xff;
        fe_fois(x, x, x);
        if (o >> (i % 8) & 1) fe_fois(x, x, b);
    }
    fe_copie(r, x);
}
static void fe_inverse(fe r, const fe a) { fe_puissance(r, a, 0xeb, 0x7f); }
static void fe_lit(fe r, const unsigned char s[32])
{
    uint64_t v[4] = { 0 };
    for (int i = 0; i < 32; i++) v[i / 8] |= (uint64_t)s[i] << (8 * (i % 8));
    r[0] = v[0] & M51; r[1] = (v[0] >> 51 | v[1] << 13) & M51; r[2] = (v[1] >> 38 | v[2] << 26) & M51;
    r[3] = (v[2] >> 25 | v[3] << 39) & M51; r[4] = v[3] >> 12 & M51;
}
static void fe_ecrit(unsigned char s[32], const fe a)
{
    fe h;
    fe_copie(h, a); fe_retenue(h); fe_retenue(h);
    uint64_t q = (h[0] + 19) >> 51;                   /* h >= p ? */
    for (int i = 1; i < 5; i++) q = (h[i] + q) >> 51;
    h[0] += 19 * q;
    for (int i = 0; i < 4; i++) { h[i + 1] += h[i] >> 51; h[i] &= M51; }
    h[4] &= M51;
    uint64_t v[4] = { h[0] | h[1] << 51, h[1] >> 13 | h[2] << 38, h[2] >> 26 | h[3] << 25, h[3] >> 39 | h[4] << 12 };
    for (int i = 0; i < 32; i++) s[i] = v[i / 8] >> (8 * (i % 8));
}
/* echange a et b si bit vaut 1, sans branchement */
static void fe_echange(fe a, fe b, uint64_t bit)
{
    for (int i = 0; i < 5; i++) { uint64_t t = (a[i] ^ b[i]) & -bit; a[i] ^= t; b[i] ^= t; }
}

void x25519(unsigned char r[32], const unsigned char scalaire[32], const unsigned char point[32])
{
    unsigned char e[32];
    memcpy(e, scalaire, 32);
    e[0] &= 248; e[31] &= 127; e[31] |= 64;
    fe x1, x2, z2, x3, z3, a, b, c, d, aa, bb, ee, a24;
    fe_lit(x1, point); fe_nombre(x2, 1); fe_nombre(z2, 0); fe_copie(x3, x1); fe_nombre(z3, 1); fe_nombre(a24, 121665);
    uint64_t echange = 0;
    for (int i = 254; i >= 0; i--) {
        uint64_t bit = e[i / 8] >> (i % 8) & 1;
        echange ^= bit; fe_echange(x2, x3, echange); fe_echange(z2, z3, echange); echange = bit;
        fe_plus(a, x2, z2); fe_moins(b, x2, z2); fe_plus(c, x3, z3); fe_moins(d, x3, z3);
        fe_fois(d, d, a); fe_fois(c, c, b);
        fe_plus(x3, d, c); fe_fois(x3, x3, x3);
        fe_moins(z3, d, c); fe_fois(z3, z3, z3); fe_fois(z3, z3, x1);
        fe_fois(aa, a, a); fe_fois(bb, b, b); fe_moins(ee, aa, bb);
        fe_fois(x2, aa, bb);
        fe_fois(z2, a24, ee); fe_plus(z2, z2, aa); fe_fois(z2, z2, ee);
    }
    fe_echange(x2, x3, echange); fe_echange(z2, z3, echange);
    fe_inverse(z2, z2); fe_fois(x2, x2, z2); fe_ecrit(r, x2);
    efface_secret(e, sizeof e);
}

/* ---------- Ed25519 : courbe d'Edwards -x^2 + y^2 = 1 + d x^2 y^2, coordonnees etendues ---------- */
struct point { fe x, y, z, t; };
static fe ed_d, racine_moins_un;
static struct point base;

static int fe_egal(const fe a, const fe b)
{
    unsigned char x[32], y[32];
    fe_ecrit(x, a); fe_ecrit(y, b);
    return !memcmp(x, y, 32);
}
static int decompresse(struct point *p, const unsigned char s[32])
{
    fe y, y2, u, v, x2, x, t, zero, un;
    unsigned char o[32];
    int signe = s[31] >> 7;
    fe_nombre(zero, 0); fe_nombre(un, 1);
    fe_lit(y, s); fe_fois(y2, y, y);
    fe_moins(u, y2, un); fe_fois(v, ed_d, y2); fe_plus(v, v, un);
    fe_inverse(v, v); fe_fois(x2, u, v);
    fe_puissance(x, x2, 0xfe, 0x0f);                  /* (p+3)/8 */
    fe_fois(t, x, x);
    if (!fe_egal(t, x2)) fe_fois(x, x, racine_moins_un);
    fe_fois(t, x, x);
    if (!fe_egal(t, x2)) return -1;
    fe_ecrit(o, x);
    if ((o[0] & 1) != signe) {
        if (fe_egal(x, zero)) return -1;
        fe_moins(x, zero, x);
    }
    fe_copie(p->x, x); fe_copie(p->y, y); fe_nombre(p->z, 1); fe_fois(p->t, x, y);
    return 0;
}
static void compresse(unsigned char s[32], const struct point *p)
{
    fe zi, x, y;
    unsigned char o[32];
    fe_inverse(zi, p->z); fe_fois(x, p->x, zi); fe_fois(y, p->y, zi);
    fe_ecrit(s, y); fe_ecrit(o, x);
    s[31] |= (o[0] & 1) << 7;
}
static void prepare_courbe(void)
{
    static int pret;
    if (pret) return;
    fe a, b, zero;
    fe_nombre(zero, 0);
    fe_nombre(a, 121666); fe_inverse(a, a); fe_nombre(b, 121665); fe_fois(a, a, b); fe_moins(ed_d, zero, a);
    fe_nombre(a, 2); fe_puissance(racine_moins_un, a, 0xfb, 0x1f);          /* 2^((p-1)/4) */
    fe y;
    unsigned char s[32];
    fe_nombre(a, 5); fe_inverse(a, a); fe_nombre(b, 4); fe_fois(y, a, b);   /* base : y = 4/5, x pair */
    fe_ecrit(s, y);
    decompresse(&base, s);
    pret = 1;
}
/* formule d'addition complete : elle sert aussi au doublement */
static void ajoute(struct point *r, const struct point *p, const struct point *q)
{
    fe a, b, c, d, e, f, g, h, t;
    fe_moins(a, p->y, p->x); fe_moins(t, q->y, q->x); fe_fois(a, a, t);
    fe_plus(b, p->y, p->x); fe_plus(t, q->y, q->x); fe_fois(b, b, t);
    fe_fois(c, p->t, q->t); fe_fois(c, c, ed_d); fe_plus(c, c, c);
    fe_fois(d, p->z, q->z); fe_plus(d, d, d);
    fe_moins(e, b, a); fe_moins(f, d, c); fe_plus(g, d, c); fe_plus(h, b, a);
    fe_fois(r->x, e, f); fe_fois(r->y, g, h); fe_fois(r->t, e, h); fe_fois(r->z, f, g);
}
static void multiplie(struct point *r, const unsigned char s[32], const struct point *p)
{
    struct point acc, somme, q = *p;
    fe_nombre(acc.x, 0); fe_nombre(acc.y, 1); fe_nombre(acc.z, 1); fe_nombre(acc.t, 0);
    for (int i = 255; i >= 0; i--) {
        uint64_t bit = s[i / 8] >> (i % 8) & 1;
        ajoute(&acc, &acc, &acc);
        ajoute(&somme, &acc, &q);
        fe_echange(acc.x, somme.x, bit); fe_echange(acc.y, somme.y, bit);
        fe_echange(acc.z, somme.z, bit); fe_echange(acc.t, somme.t, bit);
    }
    *r = acc;
}

/* ---------- scalaires modulo l = 2^252 + 27742317777372353535851937790883648493 ---------- */
static const unsigned char ordre[32] = { 0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
                                         [31] = 0x10 };
/* r - l si r >= l ; rend 1 si la soustraction a eu lieu */
static int reduit_une_fois(unsigned char r[32])
{
    unsigned char t[32];
    int emprunt = 0;
    for (int i = 0; i < 32; i++) {
        int v = r[i] - ordre[i] - emprunt;
        emprunt = v < 0;
        t[i] = v;
    }
    unsigned char m = emprunt - 1;                    /* 0xff si pas d'emprunt */
    for (int i = 0; i < 32; i++) r[i] = (t[i] & m) | (r[i] & ~m);
    return !emprunt;
}
static void modulo(unsigned char r[32], const unsigned char *n, int octets)
{
    unsigned char acc[32] = { 0 };
    for (int i = 8 * octets - 1; i >= 0; i--) {
        int retenue = n[i / 8] >> (i % 8) & 1;
        for (int k = 0; k < 32; k++) { int v = acc[k] * 2 + retenue; acc[k] = v; retenue = v >> 8; }
        reduit_une_fois(acc);
    }
    memcpy(r, acc, 32);
}
/* r = (a * b + c) mod l */
static void multiplie_ajoute(unsigned char r[32], const unsigned char a[32], const unsigned char b[32], const unsigned char c[32])
{
    uint32_t t[65] = { 0 };
    unsigned char n[65];
    for (int i = 0; i < 32; i++) {
        t[i] += c[i];
        for (int j = 0; j < 32; j++) t[i + j] += (uint32_t)a[i] * b[j];
    }
    for (int i = 0; i < 64; i++) { t[i + 1] += t[i] >> 8; n[i] = t[i]; }
    n[64] = t[64];
    modulo(r, n, 65);
}
static void condense(unsigned char r[32], const void *a, size_t na, const void *b, size_t nb, const void *c, size_t nc)
{
    struct sha512 h;
    unsigned char s[64];
    sha512_debut(&h);
    sha512_ajoute(&h, a, na); sha512_ajoute(&h, b, nb); sha512_ajoute(&h, c, nc);
    sha512_fin(&h, s);
    modulo(r, s, 64);
}
static void cle_etendue(unsigned char h[64], const unsigned char graine[32])
{
    struct sha512 c;
    sha512_debut(&c); sha512_ajoute(&c, graine, 32); sha512_fin(&c, h);
    h[0] &= 248; h[31] &= 127; h[31] |= 64;
}
void ed25519_publique(unsigned char publique[32], const unsigned char graine[32])
{
    unsigned char h[64];
    struct point p;
    prepare_courbe();
    cle_etendue(h, graine);
    multiplie(&p, h, &base);
    compresse(publique, &p);
    efface_secret(h, sizeof h);
}
void ed25519_signe(unsigned char signature[64], const void *message, size_t n, const unsigned char graine[32])
{
    unsigned char h[64], publique[32], r[32], k[32];
    struct point p;
    ed25519_publique(publique, graine);
    cle_etendue(h, graine);
    condense(r, h + 32, 32, message, n, "", 0);
    multiplie(&p, r, &base);
    compresse(signature, &p);
    condense(k, signature, 32, publique, 32, message, n);
    multiplie_ajoute(signature + 32, k, h, r);
    efface_secret(h, sizeof h); efface_secret(r, sizeof r);
}
int ed25519_verifie(const unsigned char signature[64], const void *message, size_t n, const unsigned char publique[32])
{
    struct point a, ka, sb, somme;
    unsigned char k[32], s[32], o[32];
    fe zero;
    prepare_courbe();
    memcpy(s, signature + 32, 32);
    if (reduit_une_fois(s)) return -1;                    /* S doit etre plus petit que l */
    if (decompresse(&a, publique)) return -1;
    fe_nombre(zero, 0);
    fe_moins(a.x, zero, a.x); fe_moins(a.t, zero, a.t);   /* -A */
    condense(k, signature, 32, publique, 32, message, n);
    multiplie(&ka, k, &a);
    multiplie(&sb, signature + 32, &base);
    ajoute(&somme, &sb, &ka);
    compresse(o, &somme);
    return memcmp(o, signature, 32) ? -1 : 0;
}
