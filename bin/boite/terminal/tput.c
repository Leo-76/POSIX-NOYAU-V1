static int tp_genre(const char *nom)
{
    for (unsigned i = 0; i < sizeof __ti_noms / sizeof *__ti_noms; i++) if (!strcmp(__ti_noms[i].court, nom)) return __ti_noms[i].genre;
    return 0;
}
static const char *tp_chaine(const char *nom) { char *s = tigetstr(nom); return s && s != (char *)-1 ? s : NULL; }
static void tp_envoie(const char *nom) { const char *s = tp_chaine(nom); if (s) putp(s); }
static void tp_taquets(int pas, int cols)
{
    if (!tp_chaine("tbc") || !tp_chaine("hts")) return;
    tp_envoie("cr"); tp_envoie("tbc");
    for (int c = 1; c + pas <= cols; c += pas) { for (int i = 0; i < pas; i++) putchar(' '); fflush(stdout); tp_envoie("hts"); }
    tp_envoie("cr");
}
/* les chaines d'initialisation (ou de remise a zero), puis les taquets */
static void tp_initialise(int remise)
{
    static const char *i[] = { "is1", "is2", "is3", "if", "iprog" }, *r[] = { "rs1", "rs2", "rs3", "rf" };
    int a_rs = tp_chaine("rs1") || tp_chaine("rs2") || tp_chaine("rs3") || tp_chaine("rf");
    const char **c = remise && a_rs ? r : i;
    for (int k = 0; k < (remise && a_rs ? 4 : 5); k++) {
        const char *s = tp_chaine(c[k]);
        if (!s) continue;
        if (!strcmp(c[k], "if") || !strcmp(c[k], "rf")) {            /* un nom de fichier a recopier */
            int f = open(s, O_RDONLY); char b[256]; ssize_t n;
            if (f >= 0) { fflush(stdout); while ((n = read(f, b, sizeof b)) > 0) write(1, b, n); close(f); }
        } else if (!strcmp(c[k], "iprog")) { pid_t p = fork(); if (!p) { execl(s, s, (char *)0); _exit(127); } if (p > 0) waitpid(p, NULL, 0); }
        else putp(s);
    }
    int it = tigetnum("it"), cols = tigetnum("cols");
    tp_taquets(it > 0 ? it : 8, cols > 0 ? cols : 80);
    struct termios t;
    if (!tcgetattr(2, &t)) {
        if (remise) { t.c_lflag |= ICANON | ECHO | ECHOE | ECHOK | ISIG; t.c_iflag |= ICRNL; }
        t.c_oflag |= OPOST; tcsetattr(2, TCSADRAIN, &t);
    }
}
/* une capacite et ses parametres ; rend le code de sortie, *pris le nombre de parametres lus */
static int tp_un(const char *nom, char **args, int reste, int *pris)
{
    *pris = 0;
    if (!strcmp(nom, "init")) { tp_initialise(0); return 0; }
    if (!strcmp(nom, "reset")) { tp_envoie("sgr0"); tp_envoie("cnorm"); tp_envoie("rmcup"); tp_initialise(1); return 0; }
    if (!strcmp(nom, "longname")) { const char *p = strrchr(cur_term->noms, '|'); puts(p ? p + 1 : cur_term->noms); return 0; }
    if (!strcmp(nom, "clear")) { const char *s = tp_chaine("clear"); if (!s) return 1; putp(s); return 0; }
    int genre = tp_genre(nom), n = tigetnum(nom), f = tigetflag(nom);
    const char *s = tp_chaine(nom);
    if (!genre) genre = n >= 0 ? 'n' : f == 1 ? 'b' : s ? 's' : 0;          /* capacite ajoutee par la description */
    if (!genre) { dprintf(2, "tput: %s: capacite inconnue\n", nom); return 4; }
    if (genre == 'b') return f == 1 ? 0 : 1;
    if (genre == 'n') { if (n < 0) return 255; printf("%d\n", n); return 0; }
    if (!s) return 1;
    long p[9] = { 0 };
    int veut = 0;                                       /* nombre de parametres demandes par la capacite */
    for (const char *q = s; (q = strstr(q, "%p")); q += 2) if (q[2] - '0' > veut) veut = q[2] - '0';
    for (int i = 0; i < veut && i < reste; i++) {
        char *fin; p[i] = strtol(args[i], &fin, 10);
        if (*fin || !*args[i]) p[i] = (long)args[i];
        (*pris)++;
    }
    putp(veut ? tparm(s, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8]) : s);
    return 0;
}
static int fait_tput(int ac, char **av)
{
    const char *type = NULL;
    int i = 1, r = 0, err, lot = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strncmp(av[i], "-T", 2)) { type = av[i][2] ? av[i] + 2 : av[++i]; if (!type) goto usage; }
        else if (!strcmp(av[i], "-S")) lot = 1;
        else goto usage;
    }
    if (lot ? i != ac : i >= ac) goto usage;
    if (type) { unsetenv("LINES"); unsetenv("COLUMNS"); }        /* le type impose : la taille vient de lui */
    if (setupterm((char *)type, 1, &err) != OK) { dprintf(2, "tput: terminal inconnu\n"); return 3; }
    if (lot) {
        char ligne[512], *mot[12];
        int n;
        while (fgets(ligne, sizeof ligne, stdin)) {
            n = 0;
            for (char *m = strtok(ligne, " \t\n"); m && n < 11; m = strtok(NULL, " \t\n")) mot[n++] = m;
            if (!n) continue;
            if (n == 1 && !strcmp(mot[0], "!")) break;
            int pris, e = tp_un(mot[0], mot + 1, n - 1, &pris);
            if (e > r) r = e;
        }
    } else while (i < ac) {
        /* clear, init et reset se suivent ; une capacite a parametres prend les operandes suivants */
        int pris = 0, e = tp_un(av[i], av + i + 1, ac - i - 1, &pris);
        if (e > r) r = e;
        i += 1 + pris;
    }
    fflush(stdout);
    return r;
usage:
    dprintf(2, "usage: tput [-T type] operande...\n       tput -S\n");
    return 2;
}
