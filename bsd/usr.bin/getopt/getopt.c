/* getopt lettres parametre... : remet en ordre les options d'un script, puis "--" et le reste */
#include "libc.h"

int main(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: getopt lettres parametre...\n"); return 2; }
    const char *lettres = av[1];
    int c, n = ac - 1, code = 0, k = 0;
    char **v = av + 1, *ligne;
    size_t taille = 8;
    for (int i = 2; i < ac; i++) taille += 2 * strlen(av[i]) + 4;
    if (!(ligne = malloc(taille))) { perror("getopt"); return 1; }
    v[0] = "getopt";                                 /* le nom des messages de la bibliotheque */
    while ((c = getopt(n, v, lettres)) != -1) {
        if (c == '?' || c == ':') { code = 1; continue; }
        k += snprintf(ligne + k, taille - k, "-%c ", c);
        if (optarg) k += snprintf(ligne + k, taille - k, "%s ", optarg);
    }
    k += snprintf(ligne + k, taille - k, "--");
    for (int i = optind; i < n; i++) k += snprintf(ligne + k, taille - k, " %s", v[i]);
    if (!code) puts(ligne);
    free(ligne);
    return code;
}
