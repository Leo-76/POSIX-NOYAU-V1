/* passwd [nom] : change un mot de passe (set-uid root) */
#include <libc.h>
#include <unistd.h>
#include <auth.h>
#include <crypto.h>

static int echec(const char *s) { dprintf(2, "passwd: %s\n", s); return 1; }
int main(int ac, char **av)
{
    uid_t moi = getuid();
    struct passwd *p = ac > 1 ? getpwnam(av[1]) : getpwuid(moi);
    if (!p) return echec("compte inconnu");
    char nom[64]; snprintf(nom, sizeof nom, "%s", p->pw_name);
    if (moi && p->pw_uid != moi) return echec("seul root change le mot de passe d'un autre");
    unsigned char essai[1];
    if (getentropy(essai, 1)) return echec("aucune source d'alea sure sur ce processeur, rien n'est change");
    char ancien[256], un[256], deux[256], e[AUTH_EMPREINTE];
    if (moi) {
        if (lit_secret("Ancien mot de passe : ", ancien, sizeof ancien) || shadow_lit(nom, e) || verifie_mdp(ancien, e)) {
            sleep(1);
            return echec("refuse");
        }
        efface_secret(ancien, sizeof ancien);
    }
    if (lit_secret("Nouveau mot de passe : ", un, sizeof un) || lit_secret("Encore : ", deux, sizeof deux)) return echec("rien lu");
    if (strcmp(un, deux)) return echec("les deux saisies different");
    if (strlen(un) < 6) return echec("au moins 6 caracteres");
    if (nouvelle_empreinte(un, e)) return echec("aucune source d'alea sure");
    efface_secret(un, sizeof un); efface_secret(deux, sizeof deux);
    return shadow_ecrit(nom, e) ? echec("ecriture de /etc/shadow impossible") : 0;
}
