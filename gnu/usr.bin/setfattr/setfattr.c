/* setfattr -n nom [-v valeur] fichier... | setfattr -x nom fichier... */
#include "libc.h"
#include <sys/xattr.h>

int main(int ac, char **av)
{
    int i = 1, erreur = 0;
    const char *pose = NULL, *retire = NULL, *valeur = "";
    for (; i + 1 < ac && av[i][0] == '-'; i += 2) {
        if (!strcmp(av[i], "-n")) pose = av[i + 1];
        else if (!strcmp(av[i], "-v")) valeur = av[i + 1];
        else if (!strcmp(av[i], "-x")) retire = av[i + 1];
        else break;
    }
    if (!pose == !retire || i >= ac || av[i][0] == '-') { fprintf(stderr, "usage: setfattr -n nom [-v valeur] fichier... | -x nom fichier...\n"); return 1; }
    for (; i < ac; i++)
        if (pose ? setxattr(av[i], pose, valeur, strlen(valeur), 0) : removexattr(av[i], retire)) { perror(av[i]); erreur = 1; }
    return erreur;
}
