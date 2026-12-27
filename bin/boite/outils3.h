/* fold, cal, logname, nohup, more et stty : options usuelles seulement */

static int fait_fold(int ac, char **av)
{
    int i = 1, octets = 0, mots = 0; long larg = 80;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        for (char *o = av[i] + 1; *o; o++) {
            if (*o == 'b') octets = 1; else if (*o == 's') mots = 1;
            else if (*o == 'w') { larg = atol(o[1] ? o + 1 : ++i < ac ? av[i] : ""); break; }
            else { dprintf(2, "fold: -%c non pris en charge\n", *o); return 2; }
        }
    }
    if (larg < 1 || larg > 4096) { dprintf(2, "fold: largeur invalide\n"); return 2; }
    char *l = NULL; size_t cap = 0;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            const char *p = l;
            for (;;) {
                long col = 0; size_t n = 0, coupe = 0;
                for (; p[n]; n++) {
                    long c = col + 1;
                    if (!octets && p[n] == '\t') c = col + 8 - col % 8;
                    else if (!octets && p[n] == '\b') c = col ? col - 1 : 0;
                    else if (!octets && p[n] == '\r') c = 0;
                    if (c > larg && n) break;
                    col = c;
                    if (p[n] == ' ' || p[n] == '\t') coupe = n + 1;
                }
                if (p[n] && mots && coupe) n = coupe;
                fwrite(p, 1, n, stdout); putchar('\n');
                p += n;
                if (!*p) break;
            }
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}
static int jour_semaine(int a, int m, int j)     /* 0 = dimanche */
{
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3) a--;
    if (a + (m < 3) > 1752 || (a + (m < 3) == 1752 && (m > 9 || (m == 9 && j >= 14))))
        return (a + a / 4 - a / 100 + a / 400 + t[m - 1] + j) % 7;
    return (a + a / 4 + t[m - 1] + j + 5) % 7;                /* calendrier julien */
}
/* les 8 lignes d'un mois, 20 colonnes ; septembre 1752 saute du 2 au 14 */
static void un_mois(int a, int m, int an, char s[8][24])
{
    static const char *noms[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
    static const int nb[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    char titre[24];
    if (an) snprintf(titre, sizeof titre, "%s %d", noms[m - 1], a); else snprintf(titre, sizeof titre, "%s", noms[m - 1]);
    for (int k = 0; k < 8; k++) { memset(s[k], ' ', 20); s[k][20] = 0; }
    memcpy(s[0] + (20 - strlen(titre)) / 2, titre, strlen(titre));
    memcpy(s[1], "Su Mo Tu We Th Fr Sa", 20);
    int bis = a % 4 == 0 && (a < 1752 || a % 100 || a % 400 == 0);
    int dernier = nb[m - 1] + (m == 2 && bis), col = jour_semaine(a, m, 1), lig = 2;
    for (int j = 1; j <= dernier; j++) {
        if (a == 1752 && m == 9 && j == 3) j = 14;
        if (j >= 10) s[lig][col * 3] = '0' + j / 10;
        s[lig][col * 3 + 1] = '0' + j % 10;
        if (++col == 7) col = 0, lig++;
    }
}
static void sans_fin(char *s) { int n = strlen(s); while (n && s[n - 1] == ' ') s[--n] = 0; }
static int fait_cal(int ac, char **av)
{
    int m = 0, a; char s[3][8][24];
    if (ac == 1) { time_t t = time(0); struct tm *x = localtime(&t); m = x->tm_mon + 1; a = x->tm_year + 1900; }
    else if (ac == 2) a = atoi(av[1]);
    else if (ac == 3) { m = atoi(av[1]); a = atoi(av[2]); if (m < 1) m = -1; }
    else m = -1, a = 0;
    if (a < 1 || a > 9999 || m < 0 || m > 12) { dprintf(2, "usage: cal [[mois] annee]\n"); return 2; }
    if (m) {
        un_mois(a, m, 1, s[0]);
        for (int k = 0; k < 8; k++) { sans_fin(s[0][k]); puts(s[0][k]); }
        return 0;
    }
    printf("%34d\n\n", a);
    for (int t = 1; t <= 12; t += 3) {
        for (int c = 0; c < 3; c++) un_mois(a, t + c, 0, s[c]);
        for (int k = 0; k < 8; k++) { char l[80]; snprintf(l, sizeof l, "%s  %s  %s", s[0][k], s[1][k], s[2][k]); sans_fin(l); puts(l); }
    }
    return 0;
}
static int fait_logname(void)
{
    char *n = getlogin();
    if (!n) { dprintf(2, "logname: pas de nom de connexion\n"); return 1; }
    puts(n);
    return 0;
}
static int fait_nohup(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: nohup commande [argument...]\n"); return 127; }
    signal(SIGHUP, SIG_IGN);
    if (isatty(1)) {
        int f = open("nohup.out", O_WRONLY | O_CREAT | O_APPEND, 0600);
        if (f < 0) { const char *h = getenv("HOME"); if (h) { char p[PATH_MAX]; snprintf(p, sizeof p, "%s/nohup.out", h); f = open(p, O_WRONLY | O_CREAT | O_APPEND, 0600); } }
        if (f < 0) { echec("nohup.out"); return 127; }
        dprintf(2, "nohup: sortie ajoutee a nohup.out\n");
        dup2(f, 1); close(f);
    }
    if (isatty(2)) dup2(1, 2);
    execvp(av[1], av + 1);
    int e = errno; echec(av[1]);
    return e == ENOENT ? 127 : 126;
}
/* page par page sur un terminal (espace : page ; Entree : ligne ; q : quitter), sinon copie */
static int fait_more(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) ;
    int clavier = isatty(1) ? open("/dev/tty", O_RDONLY) : -1, reste = 23;
    char *l = NULL; size_t cap = 0;
    struct termios avant, brut;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (clavier >= 0 && !reste) {
                char c = 'q';
                dprintf(2, "--More--");
                tcgetattr(clavier, &avant); brut = avant; brut.c_lflag &= ~(ICANON | ECHO); brut.c_cc[VMIN] = 1; brut.c_cc[VTIME] = 0;
                tcsetattr(clavier, TCSANOW, &brut);
                if (read(clavier, &c, 1) != 1) c = 'q';
                tcsetattr(clavier, TCSANOW, &avant);
                dprintf(2, "\r        \r");
                if (c == 'q') return erreur;
                reste = c == '\n' || c == '\r' ? 1 : 23;
            }
            puts(l); fflush(stdout); reste--;
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}
static int fait_stty(int ac, char **av)
{
    static const struct { const char *n; unsigned bit; } d[] = { { "icanon", ICANON }, { "echo", ECHO }, { "echoe", ECHOE }, { "echok", ECHOK }, { "echonl", ECHONL }, { "isig", ISIG } };
    struct termios t;
    if (tcgetattr(0, &t)) { echec("stty"); return 1; }
    if (ac == 1 || !strcmp(av[1], "-a")) {
        for (int k = 0; k < 6; k++) printf("%s%s%s", k ? " " : "", t.c_lflag & d[k].bit ? "" : "-", d[k].n);
        printf("\nintr = %d; erase = %d; kill = %d; eof = %d; min = %d; time = %d;\n", t.c_cc[VINTR], t.c_cc[VERASE], t.c_cc[VKILL], t.c_cc[VEOF], t.c_cc[VMIN], t.c_cc[VTIME]);
        return 0;
    }
    for (int i = 1; i < ac; i++) {
        const char *a = av[i]; int non = *a == '-', k = 0;
        if (!strcmp(a, "erase") || !strcmp(a, "kill")) {   /* un caractere, ^x, ^- ou undef */
            const char *v = av[++i];
            if (!v) { dprintf(2, "stty: valeur absente pour %s\n", a); return 1; }
            unsigned char c = v[0];
            if (!strcmp(v, "undef") || !strcmp(v, "^-")) c = 0;
            else if (v[0] == '^' && v[1] && !v[2]) c = v[1] == '?' ? 127 : v[1] & 31;
            else if (!v[0] || v[1]) { dprintf(2, "stty: valeur incorrecte : %s\n", v); return 1; }
            t.c_cc[*a == 'e' ? VERASE : VKILL] = c;
            continue;
        }
        if (!strcmp(a, "sane")) { t.c_cc[VERASE] = 127; t.c_cc[VKILL] = 21; t.c_lflag |= ICANON | ECHO | ECHOE | ECHOK | ISIG; t.c_lflag &= ~ECHONL; continue; }
        while (k < 6 && strcmp(a + non, d[k].n)) k++;
        if (k == 6) { dprintf(2, "stty: reglage non pris en charge : %s\n", a); return 1; }
        if (non) t.c_lflag &= ~d[k].bit; else t.c_lflag |= d[k].bit;
    }
    if (tcsetattr(0, TCSANOW, &t)) { echec("stty"); return 1; }
    return 0;
}
