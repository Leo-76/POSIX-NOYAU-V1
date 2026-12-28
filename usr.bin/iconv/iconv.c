/* iconv : convertir des fichiers d'un jeu de caracteres a un autre */
#include "libc.h"
#include <iconv.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

static int convertit(iconv_t c, int f, const char *nom, int muet)
{
    static char entree[4096], sortie[16384];
    size_t reste = 0;
    int statut = 0;
    for (;;) {
        ssize_t lu = read(f, entree + reste, sizeof entree - reste);
        if (lu < 0) { perror(nom); return 1; }
        char *e = entree;
        size_t ne = reste + lu;
        while (ne) {
            char *s = sortie;
            size_t ns = sizeof sortie;
            size_t r = iconv(c, &e, &ne, &s, &ns);
            int erreur = r == (size_t)-1 ? errno : 0;
            if (write(1, sortie, s - sortie) != s - sortie) { perror("iconv"); return 1; }
            if (erreur == E2BIG) continue;
            if (erreur == EINVAL && lu) break;          /* caractere coupe : la suite arrive */
            if (erreur) {
                if (ne) { if (!muet) fprintf(stderr, "iconv : %s : sequence invalide\n", nom); return 1; }
                statut = 1;                             /* -c : des caracteres ont ete omis */
            }
        }
        if (!lu) return statut;
        memmove(entree, e, ne);
        reste = ne;
    }
}
int main(int argc, char **argv)
{
    const char *de = "", *vers = "";
    int omet = 0, muet = 0, o, statut = 0;
    while ((o = getopt(argc, argv, "cslf:t:")) != -1)
        switch (o) {
        case 'c': omet = 1; break;
        case 's': muet = 1; break;
        case 'l': puts("ASCII\nLATIN1\nUTF-8\nUTF-16LE\nUTF-16BE\nUTF-32LE\nUTF-32BE"); return 0;
        case 'f': de = optarg; break;
        case 't': vers = optarg; break;
        default: fputs("usage : iconv [-cs] -f de -t vers [fichier...]\n", stderr); return 2;
        }
    char cible[64];
    snprintf(cible, sizeof cible, "%s%s", vers, omet ? "//IGNORE" : "");
    iconv_t c = iconv_open(cible, de);
    if (c == (iconv_t)-1) { fputs("iconv : jeu de caracteres inconnu (voir iconv -l)\n", stderr); return 2; }
    if (optind == argc) return convertit(c, 0, "entree", muet);
    for (; optind < argc; optind++) {
        int f = strcmp(argv[optind], "-") ? open(argv[optind], O_RDONLY) : 0;
        if (f < 0) { perror(argv[optind]); statut = 1; continue; }
        statut |= convertit(c, f, argv[optind], muet);
        if (f) close(f);
    }
    return statut;
}
