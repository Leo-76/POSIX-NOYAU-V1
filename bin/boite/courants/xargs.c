static int du_resume, du_tout, du_kilo, du_meme;
static long du_de(const char *chemin, unsigned long dev, int niveau)
{
    struct stat s;
    if (parc_etat(chemin, niveau, &s)) { echec(chemin); return 0; }
    if (!niveau) dev = s.st_dev;
    else if (du_meme && s.st_dev != dev) return 0;
    long blocs = (s.st_size + 511) / 512;
    if (S_ISDIR(s.st_mode) && parc_entre(chemin, niveau, &s)) {
        DIR *d = opendir(chemin); struct dirent *e;
        while (d && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) {
            char p[PATH_MAX]; snprintf(p, sizeof p, "%s/%s", chemin, e->d_name);
            blocs += du_de(p, dev, niveau + 1);
        }
        if (d) closedir(d);
    }
    if (!niveau || (!du_resume && (du_tout || S_ISDIR(s.st_mode))))
        printf("%ld\t%s\n", du_kilo ? (blocs + 1) / 2 : blocs, chemin);
    return blocs;
}

/* xargs [-0rtpx] [-E fin] [-I motif] [-L lignes] [-n nombre] [-s taille] [commande [argument...]] */
struct xargs { int trace, demande, strict, code, stop, fait; };
static void xargs_lance(struct xargs *x, char **v)
{
    if (x->trace || x->demande) {
        for (int i = 0; v[i]; i++) dprintf(2, "%s%s", i ? " " : "", v[i]);
        if (x->demande) {
            dprintf(2, " ?...");
            char r = 0, c = 0;
            int t = open("/dev/tty", O_RDONLY);
            while (t >= 0 && read(t, &c, 1) == 1 && c != '\n') if (!r) r = c;
            if (t >= 0) close(t);
            if (r != 'y' && r != 'Y' && r != 'o' && r != 'O') return;
        } else dprintf(2, "\n");
    }
    x->fait = 1;
    fflush(stdout);
    pid_t p = fork();
    if (p < 0) { echec("xargs"); x->code = x->stop = 1; return; }
    if (!p) { execvp(v[0], v); int e = errno; echec(v[0]); _exit(e == ENOENT ? 127 : 126); }
    int st;
    if (waitpid(p, &st, 0) < 0) { x->code = 1; return; }
    if (WIFSIGNALED(st)) x->code = 125, x->stop = 1;
    else if (WEXITSTATUS(st) == 255) x->code = 124, x->stop = 1;
    else if (WEXITSTATUS(st) >= 126) x->code = WEXITSTATUS(st), x->stop = 1;
    else if (WEXITSTATUS(st)) x->code = 123;
}
/* un argument : 0 a la fin de l'entree ; *fin_ligne s'il termine une ligne logique */
static int xargs_mot(char *mot, size_t taille, int zero, int ligne_entiere, int *fin_ligne)
{
    int c = getchar(), q = 0;
    size_t n = 0;
    *fin_ligne = 0;
    if (zero) {
        if (c == EOF) return 0;
        for (; c != EOF && c; c = getchar()) if (n + 1 < taille) mot[n++] = c;
        mot[n] = 0;
        *fin_ligne = 1;
        return 1;
    }
    while (c != EOF && isspace(c)) c = getchar();
    if (c == EOF) return 0;
    for (; c != EOF; c = getchar()) {
        if (q) { if (c == q) { q = 0; continue; } if (c == '\n') break; }
        else if (c == '\'' || c == '"') { q = c; continue; }
        else if (c == '\\') { if ((c = getchar()) == EOF) break; }
        else if (c == '\n' || (!ligne_entiere && isspace(c))) break;
        if (n + 1 < taille) mot[n++] = c;
    }
    if (q) { dprintf(2, "xargs: guillemet non ferme\n"); exit(1); }
    mot[n] = 0;
    /* une ligne se prolonge si elle finit par un blanc */
    if (c == '\n' || c == EOF) *fin_ligne = 1;
    else {
        while ((c = getchar()) == ' ' || c == '\t') { }
        if (c != '\n' && c != EOF) ungetc(c, stdin);
    }
    return 1;
}
static int fait_xargs(int ac, char **av)
{
    static const char *u = "xargs [-0rtpx] [-E fin] [-I motif] [-L lignes] [-n nombre] [-s taille] [commande [argument...]]";
    struct xargs x = { 0 };
    long max = 0, lignes = 0, taille = 65536;
    const char *fin = NULL, *motif = NULL;
    int i = 1, zero = 0, vide_non = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            char l = *o, *v;
            if (l == '0') zero = 1; else if (l == 'r') vide_non = 1; else if (l == 't') x.trace = 1;
            else if (l == 'p') x.demande = 1; else if (l == 'x') x.strict = 1;
            else {
                if (!strchr("EILns", l) || !(v = valeur(o, &i, ac, av))) return usage(u);
                if (l == 'E') fin = v;
                else if (l == 'I') { motif = v; x.strict = 1; max = lignes = 0; }
                else {
                    long n = atol(v);
                    if (n < 1) return usage(u);
                    if (l == 'n') max = n, lignes = 0, motif = NULL; else if (l == 'L') lignes = n, max = 0, motif = NULL; else taille = n;
                }
                break;
            }
        }
    }
    static char *v[1024], mot[4096], *fixe[256];
    int base = 0, k, fl;
    if (i == ac) fixe[base++] = "echo"; else for (; i < ac && base < 255; i++) fixe[base++] = av[i];
    size_t long_base = 0;
    for (int j = 0; j < base; j++) v[j] = fixe[j], long_base += strlen(fixe[j]) + 1;
    k = base;
    size_t longueur = long_base;
    long nl_lues = 0;
    while (!x.stop && xargs_mot(mot, sizeof mot, zero, motif != NULL, &fl)) {
        if (fin && *fin && !strcmp(mot, fin)) break;
        if (motif) {
            /* chaque argument fixe recoit la ligne a la place du motif */
            char *w[256];
            w[0] = fixe[0];
            for (int j = 1; j < base; j++) {
                static char r[8192]; size_t n = 0, m = strlen(motif);
                for (const char *s = fixe[j]; *s && n + 1 < sizeof r;) {
                    if (m && !strncmp(s, motif, m)) { n += snprintf(r + n, sizeof r - n, "%s", mot); s += m; if (n >= sizeof r) n = sizeof r - 1; }
                    else r[n++] = *s++;
                }
                r[n] = 0;
                w[j] = strdup(r);
            }
            w[base] = 0;
            xargs_lance(&x, w);
            for (int j = 1; j < base; j++) free(w[j]);
            continue;
        }
        size_t l = strlen(mot) + 1;
        if (long_base + l > (size_t)taille) { dprintf(2, "xargs: argument trop long\n"); return 1; }
        if (longueur + l > (size_t)taille) {
            if (x.strict && (max || lignes)) { dprintf(2, "xargs: ligne de commande trop longue\n"); return 1; }
            v[k] = 0; xargs_lance(&x, v);
            while (k > base) free(v[--k]);
            longueur = long_base; nl_lues = 0;
        }
        v[k++] = strdup(mot); longueur += l;
        if (fl) nl_lues++;
        if ((max && k - base >= max) || (lignes && nl_lues >= lignes) || k >= 1023) {
            v[k] = 0; xargs_lance(&x, v);
            while (k > base) free(v[--k]);
            longueur = long_base; nl_lues = 0;
        }
    }
    if (!x.stop && !motif && (k > base || (!x.fait && !vide_non && !x.demande))) { v[k] = 0; xargs_lance(&x, v); }
    return x.code ? x.code : erreur;
}
