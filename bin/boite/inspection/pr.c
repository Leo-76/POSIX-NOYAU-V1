static int fait_pr(int ac, char **av)
{
    struct pr o = { .colonnes = 1, .largeur = 0, .longueur = 66, .chiffres = 5, .debut = 1, .sepn = '\t' };
    static const char *u = "pr [+page] [-colonnes] [-adfFmprt] [-e[c][pas]] [-i[c][pas]] [-h titre] [-l lignes] [-n[c][n]] [-o marge] [-s[c]] [-w largeur] [fichier...]";
    int i = 1;
    for (; i < ac && (av[i][0] == '-' || av[i][0] == '+') && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (av[i][0] == '+') { o.debut = atoi(av[i] + 1); continue; }
        if (isdigit(av[i][1])) { o.colonnes = atoi(av[i] + 1); continue; }
        for (char *c = av[i] + 1; *c; c++) {
            if (*c == 'a') o.travers = 1; else if (*c == 'd') o.double_ = 1; else if (*c == 't') o.sans_entete = 1;
            else if (*c == 'm') o.fusion = 1; else if (*c == 'F' || *c == 'f') o.saut_page = 1;
            else if (*c == 'p') o.pause = 1; else if (*c == 'r') o.muet = 1;
            else if (*c == 'e' || *c == 'i') {            /* -e[car][pas] -i[car][pas] */
                char l = *c++, car = '\t';
                if (*c && !isdigit(*c)) car = *c++;
                int pas = isdigit(*c) ? atoi(c) : 8;
                if (pas < 1) pas = 8;
                if (pas > 256) return usage(u);
                if (l == 'e') o.tab_e = car, o.pas_e = pas; else o.tab_i = car, o.pas_i = pas;
                break;
            }
            else if (*c == 's') { o.sep = c[1] ? c[1] : '\t'; break; }
            else if (*c == 'n') {
                o.numero = 1; c++;
                if (*c && !isdigit(*c)) o.sepn = *c++;
                if (isdigit(*c)) o.chiffres = atoi(c);
                break;
            } else if (strchr("hlow", *c)) {
                char l = *c, *v = valeur(c, &i, ac, av);
                if (!v) return usage(u);
                if (l == 'h') o.titre = v; else if (l == 'l') o.longueur = atoi(v); else if (l == 'o') o.marge = atoi(v); else o.largeur = atoi(v);
                break;
            } else return usage(u);
        }
    }
    if (o.colonnes < 1 || o.colonnes > 64 || o.longueur < 1) return usage(u);
    if (!o.largeur) o.largeur = o.sep ? 512 : 72;
    int nf = i < ac ? ac - i : 1;
    if (o.fusion) {
        struct lignes *t = calloc(nf, sizeof *t);
        for (int k = 0; k < nf; k++) {
            char *un[1] = { i + k < ac ? av[i + k] : "-" };
            if (o.muet && strcmp(un[0], "-") && access(un[0], R_OK)) { erreur = 1; continue; }
            lit_tout(&t[k], 1, un, 0);
            if (o.pas_e) pr_developpe(&o, &t[k]);
        }
        pr_pages(&o, t, nf, "", time(0));
    } else for (int k = 0; k < nf; k++) {
        struct lignes t = { 0 }; struct stat s;
        char *un[1] = { i + k < ac ? av[i + k] : "-" };
        if (o.muet && i + k < ac && access(un[0], R_OK)) { erreur = 1; continue; }    /* -r : sans message */
        lit_tout(&t, 1, un, 0);
        if (o.pas_e) pr_developpe(&o, &t);
        time_t d = i + k < ac && !stat(un[0], &s) ? s.st_mtime : time(0);
        pr_pages(&o, &t, 1, i + k < ac ? un[0] : "", d);
    }
    return erreur;
}
