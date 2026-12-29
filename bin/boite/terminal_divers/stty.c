/* stty [-a|-g] | stty reglage... : le terminal de l'entree standard */
#define STTY_F(champ, nom) { #nom, champ, 0, 0 }
static const struct { const char *n; int champ; unsigned bit, masque; } stty_modes[] = {
    /* champ : 0 entree, 1 sortie, 2 controle, 3 local */
    { "parenb", 2, PARENB, PARENB }, { "parodd", 2, PARODD, PARODD }, { "cs5", 2, CS5, CSIZE }, { "cs6", 2, CS6, CSIZE },
    { "cs7", 2, CS7, CSIZE }, { "cs8", 2, CS8, CSIZE }, { "hupcl", 2, HUPCL, HUPCL }, { "cstopb", 2, CSTOPB, CSTOPB },
    { "cread", 2, CREAD, CREAD }, { "clocal", 2, CLOCAL, CLOCAL },
    { "ignbrk", 0, IGNBRK, IGNBRK }, { "brkint", 0, BRKINT, BRKINT }, { "ignpar", 0, IGNPAR, IGNPAR }, { "parmrk", 0, PARMRK, PARMRK },
    { "inpck", 0, INPCK, INPCK }, { "istrip", 0, ISTRIP, ISTRIP }, { "inlcr", 0, INLCR, INLCR }, { "igncr", 0, IGNCR, IGNCR },
    { "icrnl", 0, ICRNL, ICRNL }, { "ixon", 0, IXON, IXON }, { "ixoff", 0, IXOFF, IXOFF },
    { "opost", 1, OPOST, OPOST }, { "onlcr", 1, ONLCR, ONLCR },
    { "ocrnl", 1, OCRNL, OCRNL }, { "onlret", 1, ONLRET, ONLRET },
    { "isig", 3, ISIG, ISIG }, { "icanon", 3, ICANON, ICANON }, { "iexten", 3, IEXTEN, IEXTEN }, { "echo", 3, ECHO, ECHO },
    { "echoe", 3, ECHOE, ECHOE }, { "echok", 3, ECHOK, ECHOK }, { "echonl", 3, ECHONL, ECHONL }, { "noflsh", 3, NOFLSH, NOFLSH },
    { "tostop", 3, TOSTOP, TOSTOP } };
#define STTY_NM ((int)(sizeof stty_modes / sizeof *stty_modes))
static const struct { const char *n; int i; } stty_cc[] = { { "intr", VINTR }, { "quit", VQUIT }, { "erase", VERASE }, { "kill", VKILL },
    { "eof", VEOF }, { "eol", VEOL }, { "start", VSTART }, { "stop", VSTOP }, { "susp", VSUSP } };
#define STTY_NC ((int)(sizeof stty_cc / sizeof *stty_cc))
static unsigned *stty_champ(struct termios *t, int k) { return k == 0 ? &t->c_iflag : k == 1 ? &t->c_oflag : k == 2 ? &t->c_cflag : &t->c_lflag; }
static void stty_car(unsigned char c)
{
    if (!c) printf("<undef>"); else if (c < 32) printf("^%c", c + 64); else if (c == 127) printf("^?"); else printf("%c", c);
}
static void stty_montre(struct termios *t, int tout)
{
    struct winsize w = { 0 };
    ioctl(0, TIOCGWINSZ, &w);
    printf("speed %u baud;", t->c_ospeed);
    if (tout) printf(" rows %d; columns %d;", w.ws_row, w.ws_col);
    putchar('\n');
    for (int k = 0; k < STTY_NC; k++) { printf("%s%s = ", k ? " " : "", stty_cc[k].n); stty_car(t->c_cc[stty_cc[k].i]); putchar(';'); }
    printf("\nmin = %d; time = %d;\n", t->c_cc[VMIN], t->c_cc[VTIME]);
    for (int k = 0, n = 0; k < STTY_NM; k++) {
        int mis = (*stty_champ(t, stty_modes[k].champ) & stty_modes[k].masque) == stty_modes[k].bit;
        if (stty_modes[k].bit != stty_modes[k].masque) { if (!mis) continue; }          /* cs5 a cs8 */
        printf("%s%s%s", n++ % 8 ? " " : n > 1 ? "\n" : "", mis ? "" : "-", stty_modes[k].n);
    }
    putchar('\n');
}
/* forme de -g : les quatre champs, les deux vitesses puis les caracteres, en hexadecimal */
static void stty_garde(struct termios *t)
{
    printf("%x:%x:%x:%x:%x:%x", t->c_iflag, t->c_oflag, t->c_cflag, t->c_lflag, t->c_ispeed, t->c_ospeed);
    for (int k = 0; k < NCCS; k++) printf(":%x", t->c_cc[k]);
    putchar('\n');
}
static int stty_reprend(const char *s, struct termios *t)
{
    struct termios n = *t;
    for (int k = 0; k < 6 + NCCS; k++) {
        char *f; unsigned long v = strtoul(s, &f, 16);
        if (f == s || (*f != (k == 5 + NCCS ? 0 : ':'))) return 0;
        s = f + 1;
        if (k < 4) *stty_champ(&n, k) = v; else if (k == 4) n.c_ispeed = v; else if (k == 5) n.c_ospeed = v; else n.c_cc[k - 6] = v;
    }
    *t = n;
    return 1;
}
static void stty_sain(struct termios *t)
{
    t->c_iflag &= ~(IGNBRK | INLCR | IGNCR | ISTRIP | IXOFF); t->c_iflag |= BRKINT | ICRNL | IXON;
    t->c_oflag &= ~(OCRNL | ONLRET); t->c_oflag |= OPOST | ONLCR;
    t->c_cflag |= CREAD;
    t->c_lflag &= ~(ECHONL | NOFLSH | TOSTOP); t->c_lflag |= ISIG | ICANON | ECHO | ECHOE | ECHOK | IEXTEN;
    static const unsigned char d[][2] = { { VINTR, 3 }, { VQUIT, 28 }, { VERASE, 127 }, { VKILL, 21 }, { VEOF, 4 }, { VEOL, 0 },
                                          { VSTART, 17 }, { VSTOP, 19 }, { VSUSP, 26 } };
    for (int k = 0; k < 9; k++) t->c_cc[d[k][0]] = d[k][1];
}
static int stty_nombre(const char *s, long max, long *v)
{
    char *f;
    *v = strtol(s, &f, 10);
    return *s && !*f && *v >= 0 && *v <= max;
}
static int fait_stty(int ac, char **av)
{
    struct termios t;
    if (tcgetattr(0, &t)) { echec("stty"); return 1; }
    if (ac == 1 || (ac == 2 && !strcmp(av[1], "-a"))) { stty_montre(&t, ac == 2); return 0; }
    if (ac == 2 && !strcmp(av[1], "-g")) { stty_garde(&t); return 0; }
    for (int i = 1; i < ac; i++) {
        const char *a = av[i]; int non = *a == '-', k;
        long v;
        if (strchr(a, ':')) { if (!stty_reprend(a, &t)) goto faux; continue; }
        for (k = 0; k < STTY_NC && strcmp(a, stty_cc[k].n); k++) { }
        if (k < STTY_NC) {                      /* un caractere, ^x, ^- ou undef */
            const char *x = av[++i];
            if (!x) goto absent;
            unsigned char c = x[0];
            if (!strcmp(x, "undef") || !strcmp(x, "^-")) c = 0;
            else if (x[0] == '^' && x[1] && !x[2]) c = x[1] == '?' ? 127 : x[1] & 31;
            else if (!x[0] || x[1]) goto faux;
            t.c_cc[stty_cc[k].i] = c;
            continue;
        }
        if (!strcmp(a, "min") || !strcmp(a, "time")) {
            if (++i >= ac) goto absent;
            if (!stty_nombre(av[i], 255, &v)) goto faux;
            t.c_cc[*a == 'm' ? VMIN : VTIME] = v;
            continue;
        }
        if (!strcmp(a, "ispeed") || !strcmp(a, "ospeed")) {
            if (++i >= ac) goto absent;
            if (!stty_nombre(av[i], 4000000, &v)) goto faux;
            if (*a == 'i') cfsetispeed(&t, v); else cfsetospeed(&t, v);
            continue;
        }
        if (stty_nombre(a, 4000000, &v)) { cfsetispeed(&t, v); cfsetospeed(&t, v); continue; }
        if (!strcmp(a, "sane")) { stty_sain(&t); continue; }
        if (!strcmp(a, "nl")) { t.c_iflag &= ~ICRNL; continue; }
        if (!strcmp(a, "-nl")) { t.c_iflag |= ICRNL; t.c_iflag &= ~(INLCR | IGNCR); continue; }
        if (!strcmp(a, "raw")) { t.c_iflag = 0; t.c_oflag &= ~OPOST; t.c_lflag &= ~(ISIG | ICANON); t.c_cc[VMIN] = 1; t.c_cc[VTIME] = 0; continue; }
        if (!strcmp(a, "-raw") || !strcmp(a, "cooked")) { t.c_iflag |= BRKINT | ICRNL | IXON; t.c_oflag |= OPOST; t.c_lflag |= ISIG | ICANON; continue; }
        if (!strcmp(a, "ek")) { t.c_cc[VERASE] = 127; t.c_cc[VKILL] = 21; continue; }
        if (!strcmp(a, "evenp") || !strcmp(a, "parity")) { t.c_cflag = (t.c_cflag & ~(CSIZE | PARODD)) | CS7 | PARENB; continue; }
        if (!strcmp(a, "oddp")) { t.c_cflag = (t.c_cflag & ~CSIZE) | CS7 | PARENB | PARODD; continue; }
        if (!strcmp(a, "-evenp") || !strcmp(a, "-parity") || !strcmp(a, "-oddp")) { t.c_cflag = (t.c_cflag & ~(CSIZE | PARENB)) | CS8; continue; }
        if (!strcmp(a, "hup") || !strcmp(a, "-hup")) { if (non) t.c_cflag &= ~HUPCL; else t.c_cflag |= HUPCL; continue; }
        for (k = 0; k < STTY_NM && strcmp(a + non, stty_modes[k].n); k++) { }
        if (k == STTY_NM || (non && stty_modes[k].bit != stty_modes[k].masque)) goto faux;
        unsigned *c = stty_champ(&t, stty_modes[k].champ);
        *c &= ~stty_modes[k].masque;
        if (!non) *c |= stty_modes[k].bit;
    }
    if (tcsetattr(0, TCSADRAIN, &t)) { echec("stty"); return 1; }
    return 0;
absent:
    dprintf(2, "stty: valeur absente pour %s\n", av[ac - 1]);
    return 1;
faux:
    dprintf(2, "stty: reglage incorrect ou non pris en charge\n");
    return 1;
}
