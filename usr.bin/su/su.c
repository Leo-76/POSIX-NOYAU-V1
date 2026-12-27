/* su [-c commande] [nom] : un autre compte, apres son mot de passe sauf pour root (set-uid root) */
#include <libc.h>
#include <auth.h>
#include <crypto.h>

int main(int ac, char **av)
{
    const char *commande = NULL, *nom = "root"; int i = 1;
    if (i + 1 < ac && !strcmp(av[i], "-c")) { commande = av[i + 1]; i += 2; }
    if (i < ac) nom = av[i];
    if (nom[0] >= '0' && nom[0] <= '9') {       /* su numero : reserve a root, environnement garde */
        if (getuid() || setgid(atoi(nom)) || setuid(atoi(nom))) { dprintf(2, "su: refuse\n"); return 1; }
        execlp("sh", "sh", commande ? "-c" : (char *)0, commande, (char *)0);
        return 1;
    }
    struct passwd *p = getpwnam(nom);
    if (!p) { dprintf(2, "su: compte inconnu\n"); return 1; }
    if (getuid()) {
        char s[256], e[AUTH_EMPREINTE];
        int faux = lit_secret("Mot de passe : ", s, sizeof s) || shadow_lit(nom, e) || verifie_mdp(s, e);
        efface_secret(s, sizeof s);
        if (faux) { sleep(1); dprintf(2, "su: refuse\n"); return 1; }
    }
    devient(nom, commande);
    dprintf(2, "su: impossible de changer d'identite\n");
    return 1;
}
