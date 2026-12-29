/* unvis [fichier...] : decode la sortie de vis (\^C, \M-x, \M^C, \\) ; le reste passe tel quel. */
#include <libc.h>

static void decode(FILE *f)
{
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c != '\\') { putchar(c); continue; }
        int haut = 0, d = fgetc(f);
        if (d == 'M') {
            haut = 128;
            d = fgetc(f);
            if (d == '-') { if ((c = fgetc(f)) != EOF) putchar(c | haut); continue; }
        }
        if (d == '^') {
            if ((c = fgetc(f)) != EOF) putchar((c == '?' ? 127 : c & 31) | haut);
            continue;
        }
        if (d == '\\') { putchar('\\'); continue; }
        putchar('\\');                  /* pas une sequence de vis */
        if (d != EOF) putchar(d);
    }
}

int main(int ac, char **av)
{
    int rendu = 0;
    if (ac == 1) decode(stdin);
    for (int i = 1; i < ac; i++) {
        FILE *f = fopen(av[i], "r");
        if (!f) { perror(av[i]); rendu = 1; continue; }
        decode(f);
        fclose(f);
    }
    return fflush(stdout) ? 1 : rendu;
}
