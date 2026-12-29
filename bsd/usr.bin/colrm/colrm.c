/* colrm [debut [fin]] : retire des colonnes (comptees depuis 1) de l'entree standard */
#include "libc.h"

static long colonne_de(const char *s)
{
    char *f;
    long v = strtol(s, &f, 10);
    return isdigit((unsigned char)*s) && !*f && v > 0 ? v : -1;
}
int main(int ac, char **av)
{
    long debut = ac > 1 ? colonne_de(av[1]) : 0, fin = ac > 2 ? colonne_de(av[2]) : 0;
    if (ac > 3 || debut < 0 || fin < 0) { dprintf(2, "usage: colrm [debut [fin]]\n"); return 1; }
    long col = 0;          /* colonnes deja lues sur la ligne */
    int c, retire = 0;
    while ((c = getchar()) != EOF) {
        if (c == '\n') { col = 0; retire = 0; }
        else if ((c & 0xc0) != 0x80) {               /* les octets de suite UTF-8 suivent leur tete */
            long ici = col + 1;
            retire = debut && ici >= debut && (!fin || ici <= fin);
            if (c == '\b') col = col ? col - 1 : 0;
            else col = c == '\t' ? (col / 8 + 1) * 8 : col + 1;
        }
        if (!retire) putchar(c);
    }
    return ferror(stdin) || fflush(stdout) ? 1 : 0;
}
