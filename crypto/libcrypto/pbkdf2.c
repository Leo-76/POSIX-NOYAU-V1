/* PBKDF2 avec HMAC-SHA-256 (RFC 8018) */
#include <crypto.h>
#include <string.h>

void pbkdf2_sha256(const void *mdp, size_t n, const void *sel, size_t ns, uint32_t tours, unsigned char *r, size_t l)
{
    struct hmac256 base, h;
    hmac256_debut(&base, mdp, n);
    for (uint32_t bloc = 1; l; bloc++) {
        unsigned char u[SHA256_TAILLE], t[SHA256_TAILLE];
        unsigned char b[4] = { (unsigned char)(bloc >> 24), (unsigned char)(bloc >> 16), (unsigned char)(bloc >> 8), (unsigned char)bloc };
        h = base; hmac256_ajoute(&h, sel, ns); hmac256_ajoute(&h, b, 4); hmac256_fin(&h, u);
        memcpy(t, u, sizeof t);
        for (uint32_t i = 1; i < tours; i++) {
            h = base; hmac256_ajoute(&h, u, sizeof u); hmac256_fin(&h, u);
            for (int k = 0; k < SHA256_TAILLE; k++) t[k] ^= u[k];
        }
        size_t m = l < sizeof t ? l : sizeof t;
        memcpy(r, t, m); r += m; l -= m;
    }
    efface_secret(&base, sizeof base);
}
