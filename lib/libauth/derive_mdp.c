/* empreinte d'un mot de passe : "$p$tours$sel$cle", en hexadecimal */
#include <libc.h>
#include <auth.h>
#include <crypto.h>

int derive_mdp(const char *mdp, const unsigned char *sel, size_t ns, unsigned tours, char r[AUTH_EMPREINTE])
{
    unsigned char cle[SHA256_TAILLE];
    if (ns > 32 || !tours) return -1;
    pbkdf2_sha256(mdp, strlen(mdp), sel, ns, tours, cle, sizeof cle);
    int n = snprintf(r, AUTH_EMPREINTE, "$p$%u$", tours);
    for (size_t i = 0; i < ns; i++) n += snprintf(r + n, AUTH_EMPREINTE - n, "%02x", sel[i]);
    r[n++] = '$';
    for (int i = 0; i < SHA256_TAILLE; i++) n += snprintf(r + n, AUTH_EMPREINTE - n, "%02x", cle[i]);
    efface_secret(cle, sizeof cle);
    return 0;
}
