/* fetch [-q] [-o fichier] url : telecharge en HTTP (pas de https). -o - ecrit sur la sortie ; sans
   -o, le dernier element de l'adresse nomme le fichier. */
#include <libc.h>
#include <fetch.h>

int main(int ac, char **av)
{
    const char *sortie = NULL;
    int c, silence = 0;
    while ((c = getopt(ac, av, "qo:")) != -1) {
        if (c == 'q') silence = 1;
        else if (c == 'o') sortie = optarg;
        else goto usage;
    }
    if (ac - optind != 1) goto usage;
    const char *url = av[optind];
    if (!sortie) {
        const char *p = strrchr(url, '/');
        sortie = p && p > url + 6 && p[1] ? p + 1 : "fetch.out";
    }
    static struct fetch f;
    if (fetch_ouvre(&f, url)) { dprintf(2, "fetch: %s : %s\n", url, f.erreur); return 1; }
    int vers = strcmp(sortie, "-") ? open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0644) : 1;
    if (vers < 0) { perror(sortie); return 1; }
    char t[4096];
    long n, total = 0;
    while ((n = fetch_lit(&f, t, sizeof t)) > 0) {
        if (write(vers, t, n) != n) { perror(sortie); return 1; }
        total += n;
    }
    fetch_ferme(&f);
    if (n < 0 || (f.taille >= 0 && total != f.taille)) { dprintf(2, "fetch: transfert incomplet (%ld octets)\n", total); return 1; }
    if (vers != 1 && close(vers)) { perror(sortie); return 1; }
    if (!silence && vers != 1) printf("%s : %ld octets\n", sortie, total);
    return 0;
usage:
    dprintf(2, "usage: fetch [-q] [-o fichier] http://hote[:port]/chemin\n");
    return 2;
}
