/* vecteurs de test publics : FIPS 180-4, RFC 4231, 7914 et 8439 */
#include <libc.h>
#include <crypto.h>
#include <auth.h>

static int n, faux;
static void v(const char *nom, const unsigned char *r, const char *attendu)
{
    char h[260]; size_t l = strlen(attendu) / 2;
    for (size_t i = 0; i < l; i++) snprintf(h + 2 * i, 3, "%02x", r[i]);
    n++;
    if (strcmp(h, attendu)) { faux++; printf("ECHEC %s : %s\n", nom, h); }
}
static void c(const char *nom, int vrai) { n++; if (!vrai) { faux++; printf("ECHEC %s\n", nom); } }
int main(void)
{
    unsigned char r[128];
    struct sha256 a; struct sha512 b; struct hmac256 h;
    sha256_debut(&a); sha256_ajoute(&a, "abc", 3); sha256_fin(&a, r);
    v("sha256 abc", r, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    sha256_debut(&a); sha256_ajoute(&a, "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56); sha256_fin(&a, r);
    v("sha256 56 octets", r, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    sha512_debut(&b); sha512_ajoute(&b, "abc", 3); sha512_fin(&b, r);
    v("sha512 abc", r, "ddaf35a193617aba" "cc417349ae204131" "12e6fa4e89a97ea2" "0a9eeee64b55d39a" "2192992a274fc1a8" "36ba3c23a3feebbd" "454d4423643ce80e" "2a9ac94fa54ca49f");
    hmac256_debut(&h, "Jefe", 4); hmac256_ajoute(&h, "what do ya want for nothing?", 28); hmac256_fin(&h, r);
    v("hmac-sha256 RFC 4231 cas 2", r, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    hmac512("Jefe", 4, "what do ya want for nothing?", 28, r);
    v("hmac-sha512 RFC 4231 cas 2", r, "164b7a7bfcf819e2e395fbe73b56e0a387bd64222e831fd610270cd7ea2505549758bf75c05a994a6d034f65f8f0e6fdcaeab1a34d4a6b4b636e070a38bce737");
    pbkdf2_sha256("passwd", 6, "salt", 4, 1, r, 64);
    v("pbkdf2 RFC 7914", r, "55ac046e56e3089fec1691c22544b605f94185216dde0465e68b9d57c20dacbc49ca9cccf179b645991664b39d77ef317c71b845b1e30bd509112041d3a19783");

    unsigned char cle[32], t[16], texte[200];
    static const unsigned char nonce[12] = { 7, 0, 0, 0, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47 };
    static const unsigned char aad[12] = { 0x50, 0x51, 0x52, 0x53, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7 };
    const char *m = "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.";
    size_t l = strlen(m);
    for (int i = 0; i < 32; i++) cle[i] = 0x80 + i;
    memcpy(texte, m, l);
    aead_chiffre(cle, nonce, aad, sizeof aad, texte, l, t);
    v("chacha20 RFC 8439", texte, "d31a8d34648e60db7b86afbc53ef7ec2a4aded51296e08fea9e2b5a736ee62d6");
    v("poly1305 RFC 8439", t, "1ae10b594f09e26a7e902ecbd0600691");
    t[0] ^= 1; c("etiquette fausse refusee", aead_dechiffre(cle, nonce, aad, sizeof aad, texte, l, t) == -1); t[0] ^= 1;
    c("dechiffrement", !aead_dechiffre(cle, nonce, aad, sizeof aad, texte, l, t) && !memcmp(texte, m, l));

    char e[AUTH_EMPREINTE];
    static const unsigned char sel[4] = { 's', 'a', 'l', 't' };
    c("empreinte", !derive_mdp("passwd", sel, 4, 1, e) && !strncmp(e, "$p$1$73616c74$55ac046e56e3089f", 30));
    c("mot de passe juste", !verifie_mdp("passwd", e));
    c("mot de passe faux", verifie_mdp("Passwd", e) == -1);
    c("compte verrouille", verifie_mdp("", "*") == -1);
    c("empreinte vide", verifie_mdp("", "") == -1);
    printf("essai_crypto : %d/%d\n", n - faux, n);
    return faux != 0;
}
