/* ---------- pathchk ---------- */
static int fait_pathchk(int ac, char **av)
{
    int i = 1, portable = 0, tirets = 0, r = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'p') portable = 1; else if (*o == 'P') tirets = 1;
            else return usage("pathchk [-pP] chemin...");
        }
    }
    if (i >= ac) return usage("pathchk [-pP] chemin...");
    for (; i < ac; i++) {
        const char *p = av[i], *pourquoi = NULL;
        size_t max_nom = portable ? 14 : NAME_MAX, max_chemin = portable ? 255 : PATH_MAX - 1;
        if (!*p && (tirets || portable)) pourquoi = "chemin vide";
        else if (strlen(p) > max_chemin) pourquoi = "chemin trop long";
        for (const char *c = p; *c && !pourquoi;) {
            if (*c == '/') { c++; continue; }
            const char *fin = c; while (*fin && *fin != '/') fin++;
            if ((size_t)(fin - c) > max_nom) pourquoi = "nom trop long";
            if (tirets && *c == '-') pourquoi = "nom commencant par -";
            for (const char *x = c; portable && x < fin; x++)
                if (!isalnum(*x) && !strchr("._-", *x)) pourquoi = "caractere non portable";
            c = fin;
        }
        if (!pourquoi && !portable && *p) {             /* un prefixe qui n'est pas un repertoire consultable */
            struct stat s;
            if (stat(p, &s) && errno != ENOENT) pourquoi = strerror(errno);
        }
        if (pourquoi) { dprintf(2, "pathchk: %s : %s\n", p, pourquoi); r = 1; }
    }
    return r;
}
