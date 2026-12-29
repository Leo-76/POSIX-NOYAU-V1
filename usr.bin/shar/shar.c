/* shar fichier... : ecrit une archive que « sh archive » deplie. Textes seulement (ni octet nul ni
   autre controle) ; les dossiers nommes sont recrees, sans parcours : lister leur contenu (find).
   Une archive shar est un programme : la lire avant de l'executer. */
#include <libc.h>

/* entre apostrophes, pour le shell */
static void quote(const char *s)
{
    putchar('\'');
    for (; *s; s++) if (*s == '\'') fputs("'\\''", stdout); else putchar(*s);
    putchar('\'');
}

static int texte(FILE *f)
{
    int c;
    while ((c = fgetc(f)) != EOF)
        if (c < ' ' && c != '\n' && c != '\t' && c != '\r' && c != '\f') return 0;
    rewind(f);
    return 1;
}

int main(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: shar fichier...\n"); return 2; }
    int rendu = 0;
    puts("# archive shar : sh ce_fichier");
    for (int i = 1; i < ac; i++) {
        struct stat s;
        if (stat(av[i], &s)) { perror(av[i]); rendu = 1; continue; }
        if (S_ISDIR(s.st_mode)) { fputs("mkdir -p ", stdout); quote(av[i]); putchar('\n'); continue; }
        FILE *f = S_ISREG(s.st_mode) ? fopen(av[i], "r") : NULL;
        if (!f || !texte(f)) {
            dprintf(2, "shar: %s : illisible ou binaire, laisse de cote\n", av[i]);
            if (f) fclose(f);
            rendu = 1;
            continue;
        }
        fputs("echo x ", stdout); quote(av[i]); putchar('\n');
        fputs("sed 's/^X//' >", stdout); quote(av[i]); puts(" <<'FIN_SHAR'");
        int c, debut = 1;
        while ((c = fgetc(f)) != EOF) {
            if (debut) putchar('X');
            putchar(c);
            debut = c == '\n';
        }
        if (!debut) putchar('\n');          /* une fin de ligne est ajoutee */
        puts("FIN_SHAR");
        printf("chmod %o ", (unsigned)(s.st_mode & 0777)); quote(av[i]); putchar('\n');
        fclose(f);
    }
    puts("exit 0");
    return fflush(stdout) ? 1 : rendu;
}
