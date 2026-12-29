/* ident [-q] [fichier...] : cherche les mots cles de RCS et CVS ($Nom: valeur $) dans des fichiers,
   binaires compris. Code 0 si chaque fichier en contient. */
#include <libc.h>

static int silencieux;

static int cherche(FILE *f)
{
    char t[512];
    int c, n = 0, trouves = 0;
    while ((c = fgetc(f)) != EOF) {
        if (!n) { if (c == '$') t[n++] = c; continue; }
        t[n++] = c;
        int bon = 1;
        if (c == '$') {
            t[n] = 0;
            /* $Lettres: ... $ ou $Lettres:: ... $ */
            int k = 1;
            while (isalpha((unsigned char)t[k])) k++;
            if (k > 1 && t[k] == ':' && n > k + 3 && (t[k + 1] == ' ' || (t[k + 1] == ':' && t[k + 2] == ' ')) && t[n - 2] == ' ') {
                printf("     %s\n", t);
                trouves++;
                n = 0;
            } else { n = 1; t[0] = '$'; }
            continue;
        }
        if (c == '\n' || !c || n >= (int)sizeof t - 2) bon = 0;
        if (!bon) n = 0;
    }
    return trouves;
}

int main(int ac, char **av)
{
    int i = 1, rendu = 0;
    if (i < ac && !strcmp(av[i], "-q")) silencieux = 1, i++;
    int entree = i == ac;
    for (; i < ac || entree; i++) {
        const char *nom = entree ? "(entree)" : av[i];
        FILE *f = entree ? stdin : fopen(nom, "r");
        if (!f) { perror(nom); rendu = 1; continue; }
        if (!entree) printf("%s:\n", nom);
        if (!cherche(f)) {
            rendu = 1;
            if (!silencieux) dprintf(2, "ident: aucun mot cle dans %s\n", nom);
        }
        if (entree) break;
        fclose(f);
    }
    return fflush(stdout) ? 1 : rendu;
}
