/* newgrp [-l] [groupe] : un nouveau shell avec un autre groupe principal. Set-uid root : les droits
   sont rendus avant de lancer le shell. En cas de refus, le shell est lance sans changer de groupe. */
#include <libc.h>
int main(int ac, char **av)
{
    int i = 1, connexion = 0, r = 0;
    if (i < ac && (!strcmp(av[i], "-l") || !strcmp(av[i], "-"))) connexion = 1, i++;
    struct passwd *p = getpwuid(getuid());
    if (!p) { dprintf(2, "newgrp: utilisateur inconnu\n"); return 1; }
    gid_t g = p->pw_gid; int permis = 1;
    if (i < ac) {
        struct group *gr = getgrnam(av[i]);
        if (!gr) { char *f; long n = strtol(av[i], &f, 10); if (*av[i] && !*f) gr = getgrgid(n); }
        if (!gr) { dprintf(2, "newgrp: groupe inconnu : %s\n", av[i]); permis = 0; r = 1; }
        else {
            g = gr->gr_gid;
            permis = !getuid() || g == p->pw_gid;
            for (char **m = gr->gr_mem; !permis && *m; m++) permis = !strcmp(*m, p->pw_name);
            if (!permis) { dprintf(2, "newgrp: acces refuse au groupe %s\n", av[i]); r = 1; }
        }
    }
    uid_t u = getuid();
    if (setgid(permis ? g : getgid()) || setuid(u)) { perror("newgrp"); return 1; }
    if (connexion) {
        setenv("HOME", p->pw_dir, 1); setenv("LOGNAME", p->pw_name, 1); setenv("PATH", "/bin", 1);
        chdir(p->pw_dir);
    }
    execl("/bin/sh", "sh", (char *)0);
    perror("newgrp: sh");
    return r ? r : 126;
}
