/* empreinte neuve, avec un sel aleatoire */
#include <libc.h>
#include <unistd.h>
#include <auth.h>

#define TOURS 20000
int nouvelle_empreinte(const char *mdp, char r[AUTH_EMPREINTE])
{
    unsigned char sel[16];
    if (getentropy(sel, sizeof sel)) return -1;
    return derive_mdp(mdp, sel, sizeof sel, TOURS, r);
}
