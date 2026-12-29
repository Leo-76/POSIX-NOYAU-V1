/* fmt [-w largeur] [fichier...] : remet des paragraphes a la largeur voulue (75). Une ligne vide
   ou un changement de retrait coupe le paragraphe. */
#include <libc.h>

static int largeur = 75, colonne, retrait = -1;

static void coupe(void)
{
    if (colonne) putchar('\n');
    colonne = 0;
}

static void formate(FILE *f)
{
    char *l = NULL;
    size_t c = 0;
    while (getline(&l, &c, f) > 0) {
        int r = 0;
        char *p = l;
        while (*p == ' ' || *p == '\t') r = *p++ == '\t' ? r / 8 * 8 + 8 : r + 1;
        if (!*p || *p == '\n') { coupe(); putchar('\n'); retrait = -1; continue; }
        if (r != retrait) { coupe(); retrait = r; }
        for (char *m = strtok(p, " \t\n"); m; m = strtok(NULL, " \t\n")) {
            int lg = strlen(m);
            if (colonne && colonne + 1 + lg > largeur) coupe();
            if (!colonne) for (; colonne < retrait; colonne++) putchar(' ');
            else { putchar(' '); colonne++; }
            fputs(m, stdout);
            colonne += lg;
        }
    }
    free(l);
    coupe();
    retrait = -1;
}

int main(int ac, char **av)
{
    int c, rendu = 0;
    while ((c = getopt(ac, av, "w:")) != -1) {
        if (c != 'w' || (largeur = atoi(optarg)) < 1) { dprintf(2, "usage: fmt [-w largeur] [fichier...]\n"); return 2; }
    }
    if (optind == ac) formate(stdin);
    for (int i = optind; i < ac; i++) {
        FILE *f = fopen(av[i], "r");
        if (!f) { perror(av[i]); rendu = 1; continue; }
        formate(f);
        fclose(f);
    }
    return fflush(stdout) ? 1 : rendu;
}
