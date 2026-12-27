/* ---------- what : chaque marque "@(#)" et ce qui la suit ---------- */
static int fait_what(int ac, char **av)
{
    int i = 1, une = 0, trouve = 0;
    if (i < ac && !strcmp(av[i], "-s")) une = 1, i++;
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) return usage("what [-s] fichier...");
    for (; i < ac; i++) {
        FILE *f = ouvre(av[i]);
        if (!f) continue;
        printf("%s:\n", av[i]);
        int c, vu = 0;                  /* nombre de caracteres de la marque deja reconnus */
        while ((c = fgetc(f)) != EOF) {
            vu = c == "@(#)"[vu] ? vu + 1 : c == '@';
            if (vu < 4) continue;
            vu = 0; trouve = 1;
            putchar('\t');
            while ((c = fgetc(f)) != EOF && c && c != '"' && c != '>' && c != '\n' && c != '\\') putchar(c);
            putchar('\n');
            if (une) break;
        }
        ferme(f);
    }
    return erreur ? erreur : !trouve;
}
