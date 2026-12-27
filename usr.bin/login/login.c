/* login [nom] : ouvre une session apres le mot de passe ; reserve a root (init, getty) */
#include <libc.h>
#include <auth.h>
#include <crypto.h>

int main(int ac, char **av)
{
    if (geteuid()) { dprintf(2, "login: reserve a root\n"); return 1; }
    char nom[64], s[256], e[AUTH_EMPREINTE];
    if (ac > 1) snprintf(nom, sizeof nom, "%s", av[1]);
    else {
        size_t n = 0; char c;
        dprintf(2, "login : ");
        while (read(0, &c, 1) == 1 && c != '\n') if (n + 1 < sizeof nom) nom[n++] = c;
        nom[n] = 0;
    }
    int faux = lit_secret("Mot de passe : ", s, sizeof s) || shadow_lit(nom, e) || verifie_mdp(s, e);
    efface_secret(s, sizeof s);
    if (faux) { sleep(1); dprintf(2, "login: refuse\n"); return 1; }
    devient(nom, NULL);
    dprintf(2, "login: impossible d'ouvrir la session\n");
    return 1;
}
