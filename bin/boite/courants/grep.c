/* ---------- grep et sed ---------- */
static int fait_grep(int ac, char **av)
{
    int drapeaux = 0, v = 0, c = 0, n = 0, q = 0, liste = 0, fixe = 0, x = 0, i = 1; const char *motif = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'i') drapeaux |= REG_ICASE; else if (*p == 'E') drapeaux |= REG_EXTENDED; else if (*p == 'F') fixe = 1;
            else if (*p == 'v') v = 1; else if (*p == 'c') c = 1; else if (*p == 'n') n = 1; else if (*p == 'q') q = 1; else if (*p == 'l') liste = 1; else if (*p == 'x') x = 1;
            else if (*p == 'e') { motif = p[1] ? p + 1 : ++i < ac ? av[i] : ""; break; }
            else { dprintf(2, "grep: -%c non pris en charge\n", *p); return 2; }
        }
    }
    if (!motif) { if (i >= ac) { dprintf(2, "usage: grep [-EFivcnqlx] motif [fichier...]\n"); return 2; } motif = av[i++]; }
    regex_t r;
    if (!fixe && regcomp(&r, motif, drapeaux)) { dprintf(2, "grep: motif incorrect\n"); return 2; }
    char *l = NULL; size_t cap = 0; int trouve = 0, plusieurs = ac - i > 1;
    do {
        const char *nom = i < ac ? av[i] : NULL;
        FILE *f = ouvre(nom);
        long num = 0, nb = 0;
        while (f && ligne_de(f, &l, &cap)) {
            num++;
            int ok;
            if (fixe) ok = x ? !strcmp(l, motif) : strstr(l, motif) != NULL;
            else { regmatch_t m; ok = !regexec(&r, l, 1, &m, 0) && (!x || (m.rm_so == 0 && !l[m.rm_eo])); }
            if (ok == v) continue;
            trouve = 1; nb++;
            if (q) return 0;
            if (liste) { puts(nom ? nom : "(entree)"); break; }
            if (c) continue;
            if (plusieurs) printf("%s:", nom);
            if (n) printf("%ld:", num);
            puts(l);
        }
        if (f && c && !liste) { if (plusieurs) printf("%s:", nom); printf("%ld\n", nb); }
        ferme(f);
    } while (++i < ac);
    return erreur ? 2 : !trouve;
}
