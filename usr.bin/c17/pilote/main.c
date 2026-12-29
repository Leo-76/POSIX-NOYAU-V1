/* un fichier source donne un objet (ou sa forme preprocessee) */
static void compile(const char *nom, Tampon *objet, FILE *pre)
{
    memset(macros, 0, sizeof macros);
    nune_fois = 0;
    prepare_macros();
    char *src = lit_fichier(nom);
    if (!src) { perror(nom); exit(1); }
    Mot *m = preprocesse(decoupe(nom, src));
    if (pre) {
        int ligne = 0;
        for (; m->genre != T_FIN; m = m->s) {
            if (m->debut && ligne) fputc('\n', pre); else if (ligne) fputc(' ', pre);
            fputs(m->t, pre); ligne = 1;
        }
        fputc('\n', pre);
        return;
    }
    for (int i = 0; i < NSEC; i++) sec[i].n = 0, nrelocs[i] = 0;
    nsyms = 0; taille_bss = 0; taille_tbss = 0; compteur = 0;
    unite(m);
    ecrit_objet(objet);
}
static void usage(void)
{
    fputs("usage: c17 [-c|-E] [-o sortie] [-D nom[=valeur]] [-U nom] [-I dossier] [-g] [-s] [-O n] [-l bibliotheque] [-L dossier] fichier.c|fichier.o ...\n", stderr);
    exit(2);
}
int main(int ac, char **av)
{
    const char *sortie = NULL, *entrees[64];
    int ne = 0, seulement_objet = 0, seulement_pre = 0, nL = 0;
    const char *dL[17];
    for (int i = 1; i < ac; i++) {
        char *a = av[i];
        if (a[0] != '-' || !a[1]) { if (ne >= 64) usage(); entrees[ne++] = a; continue; }
        char o = a[1];
        if (strchr("cEgs", o) && !a[2]) { seulement_objet |= o == 'c'; seulement_pre |= o == 'E'; continue; }
        if (o == 'O') { if (!a[2] && i + 1 < ac && isdigit((unsigned char)av[i + 1][0]) && !av[i + 1][1]) i++; continue; }
        if (!strchr("oDUIlLBG", o)) usage();
        const char *v = a[2] ? a + 2 : ++i < ac ? av[i] : NULL;
        if (!v) usage();
        if (o == 'o') sortie = v;
        else if (o == 'D' || o == 'U') { if (ndefs >= 128) usage(); char *d = zalloc(strlen(v) + 2); d[0] = o; strcpy(d + 1, v); defs[ndefs++] = d; }
        else if (o == 'I') { if (nchemins >= 15) usage(); chemins[nchemins++] = v; }
        else if (o == 'L') { if (nL >= 16) usage(); dL[nL++] = v; }
        else if (o == 'l') { if (ne >= 64) usage(); entrees[ne++] = zalloc(strlen(v) + 3); strcpy((char *)entrees[ne - 1], "-l"); strcpy((char *)entrees[ne - 1] + 2, v); }
    }
    if (!ne || (sortie && (seulement_objet || seulement_pre) && ne > 1)) usage();
    chemins[nchemins++] = "/usr/include";
    Objet *objets[512];
    int no = 0;
    for (int i = 0; i < ne; i++) {
        const char *nom = entrees[i];
        if (!strncmp(nom, "-l", 2)) {               /* -lx : libx.a, sauf ce que porte la bibliotheque du systeme */
            const char *v = nom + 2;
            if (!strcmp(v, "c") || !strcmp(v, "m") || !strcmp(v, "pthread") || !strcmp(v, "rt") || !strcmp(v, "xnet") || seulement_objet || seulement_pre) continue;
            char chemin[512];
            int trouve = 0;
            dL[nL] = "/usr/lib";
            for (int k = 0; k <= nL && !trouve; k++) { snprintf(chemin, sizeof chemin, "%s/lib%s.a", dL[k], v); trouve = !access(chemin, R_OK); }
            if (!trouve) { fprintf(stderr, "c17: bibliotheque inconnue : %s\n", v); return 1; }
            no = tire_archive(copie(chemin, strlen(chemin)), objets, no, 510);
            continue;
        }
        size_t l = strlen(nom);
        if (l > 2 && !strcmp(nom + l - 2, ".a")) { if (!seulement_objet && !seulement_pre) no = tire_archive(nom, objets, no, 510); continue; }
        int c = (l > 2 && !strcmp(nom + l - 2, ".c")) || !strcmp(nom, "-") || (l > 2 && !strcmp(nom + l - 2, ".i"));
        if (seulement_pre) {
            FILE *f = sortie ? fopen(sortie, "w") : stdout;
            if (!f) { perror(sortie); return 1; }
            compile(nom, NULL, f);
            if (f != stdout) fclose(f);
            continue;
        }
        if (c) {
            Tampon t = { 0 };
            compile(nom, &t, NULL);
            if (seulement_objet) {
                char defaut[256];
                const char *b = strrchr(nom, '/');
                b = b ? b + 1 : nom;
                snprintf(defaut, sizeof defaut, "%.*so", (int)strlen(b) - 1, b);
                const char *s = sortie ? sortie : defaut;
                int f = open(s, O_WRONLY | O_CREAT | O_TRUNC, 0666);
                if (f < 0 || write(f, t.p, t.n) != (long)t.n || close(f)) { perror(s); return 1; }
            } else objets[no++] = lit_objet(nom, t.p, t.n, 0);
        } else if (l > 2 && !strcmp(nom + l - 2, ".o")) {
            if (seulement_objet) continue;
            size_t n;
            unsigned char *d = lit_binaire(nom, &n);
            objets[no++] = lit_objet(nom, d, n, 0);
        } else { fprintf(stderr, "c17: %s : genre de fichier non gere\n", nom); return 1; }
    }
    if (seulement_objet || seulement_pre) return 0;
    size_t n;
    unsigned char *d = lit_binaire(BIBLIOTHEQUE, &n);
    objets[no++] = lit_objet(BIBLIOTHEQUE, d, n, 1);
    lie(objets, no, sortie ? sortie : "a.out");
    return 0;
}
