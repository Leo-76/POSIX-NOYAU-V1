/* vis [-t] [fichier...] : rend visibles les caracteres non imprimables, sans rien perdre :
   \^C pour un controle, \M-x pour un octet au-dela de 127, \\ pour la barre. -t traite aussi les
   tabulations. unvis fait le chemin inverse. */
#include <libc.h>

static int tabs;

static void visible(int c)
{
    if (c == '\\') { fputs("\\\\", stdout); return; }
    if (c == '\n' || (c == '\t' && !tabs) || (c >= ' ' && c < 127)) { putchar(c); return; }
    if (c > 127) {
        fputs("\\M", stdout);
        c &= 127;
        if (c >= ' ' && c < 127) { printf("-%c", c); return; }
        printf("^%c", c == 127 ? '?' : c + 64);
        return;
    }
    printf("\\^%c", c == 127 ? '?' : c + 64);
}

int main(int ac, char **av)
{
    int i = 1, rendu = 0, c;
    if (i < ac && !strcmp(av[i], "-t")) tabs = 1, i++;
    if (i == ac) while ((c = getchar()) != EOF) visible(c);
    for (; i < ac; i++) {
        FILE *f = fopen(av[i], "r");
        if (!f) { perror(av[i]); rendu = 1; continue; }
        while ((c = fgetc(f)) != EOF) visible(c);
        fclose(f);
    }
    return fflush(stdout) ? 1 : rendu;
}
