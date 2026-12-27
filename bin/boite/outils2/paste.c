static int fait_paste(int ac, char **av)
{
    int serie = 0, i = 1; const char *d = "\t";
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "-s")) serie = 1;
        else if (av[i][1] == 'd') d = av[i][2] ? av[i] + 2 : ++i < ac ? av[i] : "";
        else { dprintf(2, "usage: paste [-s] [-d liste] fichier...\n"); return 2; }
    }
    char sep[32]; int ns = 0;
    for (; *d && ns < 32; d++) {
        if (*d == '\\' && d[1]) { d++; sep[ns++] = *d == 'n' ? '\n' : *d == 't' ? '\t' : *d == '0' ? 0 : *d; }
        else sep[ns++] = *d;
    }
    int n = ac - i; FILE *f[16]; char *l = NULL; size_t cap = 0;
    if (n < 1 || n > 16) { dprintf(2, "paste: de 1 a 16 fichiers\n"); return 2; }
    for (int k = 0; k < n; k++) f[k] = ouvre(av[i + k]);
#define SEP(k) do { if (ns && sep[(k) % ns]) putchar(sep[(k) % ns]); } while (0)
    if (serie) {
        for (int k = 0; k < n; k++) {
            for (int j = 0; f[k] && ligne_de(f[k], &l, &cap); j++) { if (j) SEP(j - 1); fputs(l, stdout); }
            putchar('\n');
        }
        return erreur;
    }
    for (;;) {
        static char *tenu[16]; int reste = 0;
        for (int k = 0; k < n; k++) {
            free(tenu[k]); tenu[k] = NULL;
            if (f[k] && ligne_de(f[k], &l, &cap)) tenu[k] = strdup(l), reste = 1;
        }
        if (!reste) break;
        for (int k = 0; k < n; k++) { if (k) SEP(k - 1); if (tenu[k]) fputs(tenu[k], stdout); }
        putchar('\n');
    }
#undef SEP
    return erreur;
}
