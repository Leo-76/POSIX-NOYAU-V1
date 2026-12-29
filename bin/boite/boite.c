/* Les utilitaires reunis en un programme : le nom sous lequel il est appele choisit la commande */
#include <libc.h>
#include <sys/ioctl.h>
#include <posix.h>
#include <langinfo.h>
#include <wchar.h>
#include <codec.h>
#include "../../bsd/usr.bin/gzip/deflate.h"
#include "commun/outils.c"
#include "base/mode.c"
#include "courants.h"
#include "base/chown.c"
#include "base/echo.c"
#include "base/cat.c"
#include "base/pwd.c"
#include "base/rmdir.c"
#include "base/mkfifo.c"
#include "base/touch.c"
#include "base/chmod.c"
#include "base/head.c"
#include "base/env.c"
#include "base/uname.c"
#include "base/sleep.c"
#include "base/free.c"
#include "base/arret.c"
int main(int ac, char **av)
{
    const char *c = strrchr(av[0], '/'); c = c ? c + 1 : av[0];
    if (!strcmp(c, "boite") && ac > 1) { av++; ac--; c = av[0]; }
#define EST(x) (!strcmp(c, x))
    /* sortie par ligne sur un terminal, par blocs vers un fichier ou un tube */
    setlocale(LC_ALL, "");         /* sans effet si aucune locale n'est demandee */
    int r = fait_outil(c, ac, av);
    if (r >= 0) { fflush(stdout); return r; }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (EST("true")) return 0;
    if (EST("false")) return 1;
    if (EST("echo")) return fait_echo(ac, av);
    if (EST("cat")) return fait_cat(ac, av);
    if (EST("pwd")) return fait_pwd(ac, av);
    if (EST("rmdir")) return fait_rmdir(ac, av);
    if (EST("mkfifo")) return fait_mkfifo(ac, av);
    if (EST("touch")) return fait_touch(ac, av);
    if (EST("chmod")) return fait_chmod(ac, av);
    if (EST("chown")) return fait_chown(ac, av, 0);
    if (EST("chgrp")) return fait_chown(ac, av, 1);
    if (EST("head")) return fait_head(ac, av);
    if (EST("env")) return fait_env(ac, av);
    if (EST("uname")) return fait_uname(ac, av);
    if (EST("sleep") && ac > 1) return fait_sleep(ac, av);
    if (EST("free")) return fait_free(ac, av);
    if (EST("arret")) return fait_arret(ac, av);
    dprintf(2, "%s: usage invalide ou commande inconnue\n", c);
    return 2;
}
