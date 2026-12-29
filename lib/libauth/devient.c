/* prend l'identite d'un compte et lance un shell avec un environnement neuf */
#include <libc.h>
#include <auth.h>

int devient(const char *nom, const char *commande)
{
    struct passwd *p = getpwnam(nom);
    if (!p) return -1;
    static char maison[128], qui[64];
    snprintf(maison, sizeof maison, "HOME=%s", p->pw_dir);
    snprintf(qui, sizeof qui, "LOGNAME=%s", p->pw_name);
    char *env[] = { "PATH=/bin", "TERM=vt100", maison, qui, NULL };
    if (initgroups(p->pw_name, p->pw_gid) || setgid(p->pw_gid) || setuid(p->pw_uid)) return -1;
    if (chdir(p->pw_dir)) chdir("/");
    char *av[] = { "sh", commande ? "-c" : NULL, (char *)commande, NULL };
    execve("/bin/sh", av, env);
    return -1;
}
