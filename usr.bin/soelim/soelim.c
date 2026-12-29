/* soelim [fichier...] : remplace chaque ligne « .so nom » par le contenu du fichier nomme, comme le
   demandent nroff et troff. Huit niveaux au plus. */
#include <libc.h>

static int rendu;

static void inclut(const char *nom, int niveau)
{
    FILE *f = strcmp(nom, "-") ? fopen(nom, "r") : stdin;
    if (!f) { perror(nom); rendu = 1; return; }
    char *l = NULL;
    size_t c = 0;
    while (getline(&l, &c, f) > 0) {
        if (strncmp(l, ".so", 3) || (l[3] != ' ' && l[3] != '\t')) { fputs(l, stdout); continue; }
        char *m = l + 3;
        while (*m == ' ' || *m == '\t') m++;
        m[strcspn(m, " \t\n")] = 0;
        if (niveau == 8) { dprintf(2, "soelim: %s : inclusions trop profondes\n", m); rendu = 1; continue; }
        if (*m) inclut(m, niveau + 1);
    }
    free(l);
    if (f != stdin) fclose(f);
}

int main(int ac, char **av)
{
    if (ac == 1) inclut("-", 0);
    for (int i = 1; i < ac; i++) inclut(av[i], 0);
    return fflush(stdout) ? 1 : rendu;
}
