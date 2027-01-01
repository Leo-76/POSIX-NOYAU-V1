/* Essais faits par le noyau lui-meme au demarrage : cat /dev/essais_noyau.
   Fonctions memoire, SHA-256 (valeur connue de "abc", FIPS 180-4) et allocateur de pages. */
#include "../dev/pilote.h"
#include "../../include/crypto.h"

static char bilan[128];
static u32 taille;

static void ligne(const char *nom, int reussi)
{
    for (const char *s = nom; *s && taille < sizeof bilan - 8; s++) bilan[taille++] = *s;
    for (const char *s = reussi ? " : ok\n" : " : ECHEC\n"; *s && taille < sizeof bilan; s++) bilan[taille++] = *s;
}

static int memoire(void)
{
    char t[16] = "abcdefghij";
    memmove(t + 2, t, 8);                                 /* zones qui se recouvrent */
    if (memcmp(t, "ababcdefgh", 10)) return 0;
    memset(t, 'z', 3);
    return !memcmp(t, "zzzbcdefgh", 10) && memcmp("a", "b", 1) < 0;
}

static int empreinte(void)
{
    static const u8 attendu[8] = { 0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea };
    struct sha256 s;
    unsigned char e[32];
    sha256_debut(&s);
    sha256_ajoute(&s, "abc", 3);
    sha256_fin(&s, e);
    return !memcmp(e, attendu, sizeof attendu);
}

static int pages(void)
{
    u64 avant = pages_libres();
    u8 *a = page_alloc(), *b = page_alloc();
    int bon = a && b && a != b && !((u64)a % PAGE) && !((u64)b % PAGE) && pages_libres() == avant - 2;
    if (a) page_free(a);
    if (b) page_free(b);
    return bon && pages_libres() == avant;
}

static int sonde(void)
{
    ligne("memoire", memoire());
    ligne("sha256", empreinte());
    ligne("pages", pages());
    return 0;
}
static long lit(struct file *f, u8 *u, u64 n)
{
    if (f->off >= taille) return 0;
    if (n > taille - f->off) n = taille - f->off;
    memcpy(u, bilan + f->off, n);
    f->off += n;
    return (long)n;
}
const struct pilote pilote_essais_noyau = { "/dev/essais_noyau", 0444, sonde, lit, NULL, NULL, 0 };
