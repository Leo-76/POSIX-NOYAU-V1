/* compare un mot de passe a une empreinte */
#include <libc.h>
#include <auth.h>
#include <crypto.h>

static int chiffre(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
int verifie_mdp(const char *mdp, const char *e)
{
    unsigned char sel[32]; size_t ns = 0; char r[AUTH_EMPREINTE] = { 0 }, a[AUTH_EMPREINTE] = { 0 };
    if (strncmp(e, "$p$", 3) || strlen(e) >= AUTH_EMPREINTE) return -1;
    char *s; unsigned long tours = strtoul(e + 3, &s, 10);
    if (*s++ != '$' || !tours || tours > 1000000) return -1;
    for (; *s && *s != '$'; s += 2) {
        int h = chiffre(s[0]), b = h < 0 ? -1 : chiffre(s[1]);
        if (b < 0 || ns == sizeof sel) return -1;
        sel[ns++] = h << 4 | b;
    }
    if (derive_mdp(mdp, sel, ns, tours, r)) return -1;
    strcpy(a, e);
    return compare_secret(a, r, sizeof a) ? -1 : 0;
}
