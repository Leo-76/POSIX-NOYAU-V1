/* login [nom] : ouvre une session apres le mot de passe ; reserve a root (init, getty) */
#include <libc.h>
#include <auth.h>
#include <crypto.h>
#include <utmpx.h>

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
    /* la session est notee (who, users) : le shell garde ce numero de processus */
    struct utmpx u = { .ut_type = USER_PROCESS, .ut_pid = getpid() };
    const char *tn = isatty(0) ? ttyname(0) : NULL;
    strlcpy(u.ut_line, tn && !strncmp(tn, "/dev/", 5) ? tn + 5 : "?", sizeof u.ut_line);
    size_t nl = strlen(u.ut_line);                 /* les derniers caracteres : pts/0 et pts/1 different */
    strlcpy(u.ut_id, u.ut_line + (nl > 3 ? nl - 3 : 0), sizeof u.ut_id);
    strlcpy(u.ut_user, nom, sizeof u.ut_user);
    u.ut_tv.tv_sec = time(NULL);
    pututxline(&u);
    if (setlogin(nom)) { perror("login: setlogin"); return 1; }
    devient(nom, NULL);
    dprintf(2, "login: impossible d'ouvrir la session\n");
    return 1;
}
