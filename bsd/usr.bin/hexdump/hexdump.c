/* hexdump [-Cv] [-n longueur] [-s saut] [fichier...] : contenu en hexadecimal */
#include "libc.h"

static FILE *f;
static int suivant, ac_, erreur;
static char **av_;

static int octet(void)          /* les fichiers se suivent comme un seul */
{
    for (;;) {
        if (f) {
            int c = getc(f);
            if (c != EOF) return c;
            if (f != stdin) fclose(f);
            f = NULL;
        }
        if (suivant >= ac_) return EOF;
        if (!(f = fopen(av_[suivant], "r"))) { perror(av_[suivant]); erreur = 1; }
        suivant++;
    }
}

int main(int ac, char **av)
{
    int i = 1, canonique = 0, tout = 0;
    long longueur = -1, saut = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        char *fin;
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-C")) canonique = 1;
        else if (!strcmp(av[i], "-v")) tout = 1;
        else if ((!strcmp(av[i], "-n") || !strcmp(av[i], "-s")) && i + 1 < ac) {
            long v = strtol(av[i + 1], &fin, 0);
            if (*fin || v < 0) goto usage;
            if (av[i][1] == 'n') longueur = v; else saut = v;
            i++;
        } else goto usage;
    }
    ac_ = ac; av_ = av; suivant = i;
    if (i == ac) f = stdin;
    long position = 0;
    while (position < saut && octet() != EOF) position++;
    unsigned char b[16], avant[16];
    int deja = 0, etoile = 0;
    for (;;) {
        int k = 0, c;
        while (k < 16 && longueur != 0 && (c = octet()) != EOF) { b[k++] = c; if (longueur > 0) longueur--; }
        if (!k) break;
        if (!tout && deja && k == 16 && !memcmp(b, avant, 16)) {      /* lignes repetees : une etoile */
            if (!etoile) puts("*");
            etoile = 1;
        } else {
            etoile = 0;
            if (canonique) {
                printf("%08lx  ", position);
                for (int j = 0; j < 16; j++) { if (j < k) printf("%02x ", b[j]); else fputs("   ", stdout); if (j == 7) putchar(' '); }
                fputs(" |", stdout);
                for (int j = 0; j < k; j++) putchar(isprint(b[j]) ? b[j] : '.');
                puts("|");
            } else {
                printf("%07lx", position);
                for (int j = 0; j < k; j += 2) printf(" %04x", b[j] | (j + 1 < k ? b[j + 1] << 8 : 0));
                putchar('\n');
            }
        }
        memcpy(avant, b, 16);
        deja = 1;
        position += k;
        if (k < 16) break;
    }
    if (position) printf(canonique ? "%08lx\n" : "%07lx\n", position);
    return fflush(stdout) ? 1 : erreur;
usage:
    dprintf(2, "usage: hexdump [-Cv] [-n longueur] [-s saut] [fichier...]\n");
    return 1;
}
