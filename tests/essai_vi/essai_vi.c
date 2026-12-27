/* essais de vi, ex, terminfo et curses : les touches passent par un tube, on compare le fichier obtenu */
#include <libc.h>
#include <curses.h>
#include <term.h>
#include <fcntl.h>

static int fautes, nombre;
#define F "/tmp/essai_vi.txt"
#define S "/tmp/essai_vi.out"

static void ecrit(const char *nom, const char *t) { int f = open(nom, O_WRONLY | O_CREAT | O_TRUNC, 0644); write(f, t, strlen(t)); close(f); }
static const char *lit(const char *nom)
{
    static char b[4096];
    int f = open(nom, O_RDONLY);
    ssize_t n = f < 0 ? 0 : read(f, b, sizeof b - 1);
    b[n > 0 ? n : 0] = 0; close(f);
    return b;
}
/* lance av avec "entree" sur son entree standard, sortie dans S ; rend le code de sortie */
static int lance(char *const av[], const char *entree)
{
    int t[2];
    pipe(t);
    pid_t p = fork();
    if (!p) {
        int s = open(S, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        dup2(t[0], 0); dup2(s, 1); close(t[0]); close(t[1]); close(s);
        execvp(av[0], av); _exit(126);
    }
    close(t[0]);
    write(t[1], entree, strlen(entree));
    close(t[1]);
    int st;
    waitpid(p, &st, 0);
    return WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
}
static void essai(int ligne, char *const av[], const char *avant, const char *touches, const char *apres)
{
    nombre++;
    ecrit(F, avant);
    int r = lance(av, touches);
    const char *obtenu = lit(F);
    if (r || strcmp(obtenu, apres)) { printf("ECHEC essai_vi ligne %d (code %d) : \"%s\"\n", ligne, r, obtenu); fautes++; }
}
static void vi(int ligne, const char *avant, const char *touches, const char *apres)
{
    static char *av[] = { "vi", F, 0 };
    char k[512];
    snprintf(k, sizeof k, "%s:wq\r", touches);
    essai(ligne, av, avant, k, apres);
}
static void ex(int ligne, const char *avant, const char *cmds, const char *apres)
{
    static char *av[] = { "ex", "-s", F, 0 };
    char k[512];
    snprintf(k, sizeof k, "%s\nwq\n", cmds);
    essai(ligne, av, avant, k, apres);
}
#define VI(a, k, b) vi(__LINE__, a, k, b)
#define EX(a, k, b) ex(__LINE__, a, k, b)
#define V(c) do { nombre++; if (!(c)) { printf("ECHEC essai_vi ligne %d\n", __LINE__); fautes++; } } while (0)
#define TROIS "un deux trois\nquatre cinq\nsix\n"

static void mode_vi(void)
{
    VI("", "ibonjour\nle monde\033", "bonjour\nle monde\n");
    VI(TROIS, "x", "n deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "3x", "deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "dw", "deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "2dw", "trois\nquatre cinq\nsix\n");
    VI(TROIS, "wdw", "un trois\nquatre cinq\nsix\n");
    VI(TROIS, "de", " deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "d$", "\nquatre cinq\nsix\n");
    VI(TROIS, "wD", "un \nquatre cinq\nsix\n");
    VI(TROIS, "dd", "quatre cinq\nsix\n");
    VI(TROIS, "2dd", "six\n");
    VI(TROIS, "dj", "six\n");
    VI(TROIS, "Gdd", "un deux trois\nquatre cinq\n");
    VI(TROIS, "ddp", "quatre cinq\nun deux trois\nsix\n");
    VI(TROIS, "yyP", "un deux trois\nun deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "yyGp", "un deux trois\nquatre cinq\nsix\nun deux trois\n");
    VI(TROIS, "\"ayyj\"ap", "un deux trois\nquatre cinq\nun deux trois\nsix\n");
    VI(TROIS, "cwUN\033", "UN deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "ccvide\033", "vide\nquatre cinq\nsix\n");
    VI(TROIS, "wC...\033", "un ...\nquatre cinq\nsix\n");
    VI(TROIS, "A!\033", "un deux trois!\nquatre cinq\nsix\n");
    VI(TROIS, "jI> \033", "un deux trois\n> quatre cinq\nsix\n");
    VI(TROIS, "onouvelle\033", "un deux trois\nnouvelle\nquatre cinq\nsix\n");
    VI(TROIS, "Oavant\033", "avant\nun deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "3i=\033", "===un deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "J", "un deux trois quatre cinq\nsix\n");
    VI(TROIS, "~w~", "Un Deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "rX3lrY", "Xn Yeux trois\nquatre cinq\nsix\n");
    VI(TROIS, "RABC\033", "ABCdeux trois\nquatre cinq\nsix\n");
    VI(TROIS, "fdD", "un \nquatre cinq\nsix\n");
    VI(TROIS, "dtt", "trois\nquatre cinq\nsix\n");
    VI(TROIS, "$Fdd;", "un deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "/cinq\rcwCINQ\033", "un deux trois\nquatre CINQ\nsix\n");
    VI(TROIS, "/i\rnx", "un deux trois\nquatre cnq\nsix\n");
    VI(TROIS, "?six\rdd", "un deux trois\nquatre cinq\n");
    VI(TROIS, "dwj0.", "deux trois\ncinq\nsix\n");
    VI(TROIS, "x..", "deux trois\nquatre cinq\nsix\n");
    VI(TROIS, "A;\033j.j.", "un deux trois;\nquatre cinq;\nsix;\n");
    VI(TROIS, "dwu", TROIS);
    VI(TROIS, "dduu", "quatre cinq\nsix\n");
    VI(TROIS, ">j", "\tun deux trois\n\tquatre cinq\nsix\n");
    VI("\ta\n\t\tb\n", "<G", "a\n\tb\n");
    VI("f(a, (b), c) fin\n", "f(d%", "f fin\n");
    VI("a\nb\n\nc\n", "d}", "\nc\n");
    VI(TROIS, "majd'a", "six\n");
    VI(TROIS, "2GdG", "un deux trois\n");
    VI(TROIS, "G''dd", "quatre cinq\nsix\n");
    VI(TROIS, "xxxU", TROIS);
    VI("c\na\nb\n", "!Gsort\r", "a\nb\nc\n");
    VI(TROIS, ":2d\r", "un deux trois\nsix\n");
    VI(TROIS, ":%s/[aeiou]/_/g\r", "_n d__x tr__s\nq__tr_ c_nq\ns_x\n");
    VI(TROIS, "qqq\033\"qyy", TROIS);
    VI("abc\n", "0\"ayl$\"ap", "abca\n");
    VI("x\n", "i\t\033:set ai\ro.\n..\033", "\tx\n\t.\n\t..\n");
    { static char *av[] = { "vi", F, 0 };       /* sortir sans enregistrer */
      essai(__LINE__, av, TROIS, "dd:q\r:q!\r", TROIS);
      essai(__LINE__, av, TROIS, "ddZZ", "quatre cinq\nsix\n"); }
}
static void mode_ex(void)
{
    EX(TROIS, "1d", "quatre cinq\nsix\n");
    EX(TROIS, "%s/\\(deux\\) \\(trois\\)/\\2 \\1/", "un trois deux\nquatre cinq\nsix\n");
    EX(TROIS, "g/i[nx]/d", "un deux trois\n");
    EX(TROIS, "v/six/d", "six\n");
    EX(TROIS, "1m$", "quatre cinq\nsix\nun deux trois\n");
    EX(TROIS, "3t0", "six\nun deux trois\nquatre cinq\nsix\n");
    EX(TROIS, "2a\nici\n.", "un deux trois\nquatre cinq\nici\nsix\n");
    EX(TROIS, "1i\ntete\n.", "tete\nun deux trois\nquatre cinq\nsix\n");
    EX(TROIS, "2,3c\nfin\n.", "un deux trois\nfin\n");
    EX(TROIS, "1,3j", "un deux trois quatre cinq six\n");
    EX(TROIS, "/quatre/,$d", "un deux trois\n");
    EX(TROIS, "2ka\n1\n'ad", "un deux trois\nsix\n");
    EX(TROIS, "1y\n$pu", "un deux trois\nquatre cinq\nsix\nun deux trois\n");
    EX("b\nc\na\n", "%!sort", "a\nb\nc\n");
    EX(TROIS, "$r !echo lu", "un deux trois\nquatre cinq\nsix\nlu\n");
    EX(TROIS, "%>\n1<", "un deux trois\n\tquatre cinq\n\tsix\n");
    EX("aAa\n", "set ic\n1s/a/x/g", "xxx\n");
    EX(TROIS, "1s/un/& &/\n1&", "un un un deux trois\nquatre cinq\nsix\n");
    static char *av[] = { "ex", "-s", F, 0 };
    ecrit(F, TROIS);
    V(!lance(av, "2p\n=\nq\n") && !strcmp(lit(S), "quatre cinq\n3\n"));
    V(lance(av, "99p\nq\n") == 1);
    V(!lance(av, "1d\nw /tmp/essai_vi.2\nq!\n") && !strcmp(lit("/tmp/essai_vi.2"), "quatre cinq\nsix\n") && !strcmp(lit(F), TROIS));
    unlink("/tmp/essai_vi.2");
}
static void terminaux(void)
{
    V(setupterm("vt100", 1, NULL) == OK);
    V(tigetnum("cols") > 0 && tigetflag("am") == 1 && tigetflag("cols") == -1 && tigetnum("am") == -2 && !tigetstr("absent"));
    V(!strcmp(tparm(tigetstr("cup"), 4L, 9L, 0L, 0L, 0L, 0L, 0L, 0L, 0L), "\033[5;10H"));
    V(!strcmp(tparm("%?%p1%{8}%<%t3%p1%d%e%p1%{16}%<%t9%p1%{8}%-%d%e38;5;%p1%d%;", 12L, 0L, 0L, 0L, 0L, 0L, 0L, 0L, 0L), "94"));
    V(!strcmp(tparm("%p1%03d|%p2%s|%p1%{2}%*%c", 33L, (long)"ab", 0L, 0L, 0L, 0L, 0L, 0L, 0L), "033|ab|B"));
    int e;
    V(setupterm("inconnu", 1, &e) == ERR && e == 0);
    ecrit(F, "# essai\nmien|autre|mon terminal,\n\tam, cols#42,\n\tclear=\\E[2J^G, use=vt100,\n");
    static char *tic[] = { "tic", "-o", "/tmp/ti", F, 0 };
    V(!lance(tic, ""));
    setenv("TERMINFO", "/tmp/ti", 1);
    V(setupterm("autre", 1, &e) == OK && !strcmp(tigetstr("clear"), "\033[2J\007") && tigetstr("cup"));
    static char *ic[] = { "infocmp", "mien", 0 };
    V(!lance(ic, "") && strstr(lit(S), "cols#42") && strstr(lit(S), "clear=\\E[2J^G"));
    static char *ic2[] = { "infocmp", "-d", "mien", "vt100", 0 };
    V(!lance(ic2, "") && strstr(lit(S), "cols: '42', '80'."));
    unsetenv("TERMINFO");
    unlink("/tmp/ti/m/mien"); unlink("/tmp/ti/a/autre"); rmdir("/tmp/ti/m"); rmdir("/tmp/ti/a"); rmdir("/tmp/ti");
    static char *tp[] = { "tput", "-Tvt100", "cup", "2", "3", 0 };
    V(!lance(tp, "") && !strcmp(lit(S), "\033[3;4H"));
    static char *tc[] = { "tput", "-T", "vt100", "cols", 0 };
    V(!lance(tc, "") && atoi(lit(S)) > 0);
    static char *tx[] = { "tput", "-Tvt100", "absent", 0 }, *ty[] = { "tput", "-Tinconnu", "clear", 0 };
    V(lance(tx, "") == 4 && lance(ty, "") == 3);
    static char *tb[] = { "tabs", "-Tvt100", "5,9", 0 };
    V(!lance(tb, "") && strstr(lit(S), "\033[3g    \033H    \033H"));
}
static void ecran(void)
{
    /* curses sur un tube : on verifie ce qui est garde dans la fenetre et que la sortie contient le texte */
    int s = dup(1), f = open(S, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    dup2(f, 1); close(f);
    int bon = initscr() != NULL;
    bon &= erasechar() == 127 && killchar() == 21 && baudrate() == 115200;
    mvprintw(2, 3, "bonjour %d", 42);
    WINDOW *w = newwin(3, 10, 5, 5), *d = derwin(w, 1, 4, 1, 1);
    box(w, 0, 0); waddstr(d, "abcdef");
    bon &= w->l[0][0] == ACS_ULCORNER && (w->l[1][1] & A_CHARTEXT) == 'a' && (w->l[1][4] & A_CHARTEXT) == 'd';
    scrollok(stdscr, TRUE);
    bon &= (mvinch(2, 3) & A_CHARTEXT) == 'b';
    scrl(1);
    bon &= (mvinch(1, 3) & A_CHARTEXT) == 'b';
    attron(A_BOLD); mvaddch(0, 0, 'G'); attroff(A_BOLD);
    refresh(); wrefresh(w);
    delwin(d); delwin(w);
    endwin();
    dup2(s, 1); close(s);
    V(bon);
    V(strstr(lit(S), "bonjour") && strstr(lit(S), "\033[1mG"));
}
/* le reste de curses : fenetres, tampons, recopies, saisie, etiquettes */
static void curses_etendu(void)
{
    char t[64];
    chtype c[16];
    int ent[2];
    pipe(ent);
    FILE *sortie = fopen(S, "w"), *entree = fdopen(ent[0], "r");
    V(sortie && entree);
    V(slk_init(1) == OK);
    SCREEN *sc = newterm("vt100", sortie, entree);
    V(sc != NULL);
    if (!sc) return;
    V(LINES == 23 && COLS == 80);                          /* une ligne pour les etiquettes */
    WINDOW *w = newwin(4, 12, 2, 2);
    V(mvwaddstr(w, 0, 0, "abcdef") == OK && winnstr(w, t, 0) == 0);
    wmove(w, 0, 0); V(winnstr(w, t, 3) == 3 && !strcmp(t, "abc"));
    V(mvwinsstr(w, 0, 1, "XY") == OK && mvwinnstr(w, 0, 0, t, 8) == 8 && !strcmp(t, "aXYbcdef"));
    V(mvwdelch(w, 0, 1) == OK && mvwinnstr(w, 0, 0, t, 7) == 7 && !strcmp(t, "aYbcdef"));
    V(mvwaddchnstr(w, 1, 9, (chtype[]){ 'u', 'v', 'w', 'x', 0 }, -1) == OK && mvwinchnstr(w, 1, 9, c, 10) == OK && c[2] == 'w' && c[3] == 0);
    V(mvwchgat(w, 0, 0, 2, A_BOLD, 0, NULL) == OK && (mvwinch(w, 0, 1) & A_BOLD) && !(mvwinch(w, 0, 2) & A_BOLD));
    V(wattr_on(w, WA_UNDERLINE, NULL) == OK && mvwaddch(w, 2, 0, 'u') == OK && (mvwinch(w, 2, 0) & A_UNDERLINE));
    wattrset(w, 0);
    attr_t a; short p;
    V(wattr_set(w, WA_REVERSE, 3, NULL) == OK && wattr_get(w, &a, &p, NULL) == OK && (a & A_REVERSE) && p == 3);
    wattrset(w, 0);
    wrefresh(w);
    V(!is_wintouched(w));
    mvwaddch(w, 3, 0, 'z');
    V(is_linetouched(w, 3) && !is_linetouched(w, 0) && untouchwin(w) == OK && !is_wintouched(w) && touchline(w, 1, 1) == OK && is_linetouched(w, 1));
    WINDOW *x = dupwin(w), *y = newwin(4, 12, 3, 4);
    V(x && y && mvwinch(x, 3, 0) == 'z');
    mvwaddstr(y, 0, 0, "..........");
    V(overlay(w, y) == OK && (mvwinch(y, 0, 0) & A_CHARTEXT) == '.');          /* ligne 1 de w, blanche : transparente */
    V(overwrite(w, y) == OK && mvwinch(y, 0, 0) == ' ');
    V(copywin(w, y, 0, 0, 1, 1, 1, 3, 0) == OK && (mvwinch(y, 1, 1) & A_CHARTEXT) == 'a' && copywin(w, y, 0, 0, 0, 0, 9, 9, 0) == ERR);
    WINDOW *d = derwin(w, 2, 4, 1, 2);
    int py, px;
    getparyx(d, py, px);
    V(d && py == 1 && px == 2 && mvderwin(d, 0, 0) == OK && (mvwinch(d, 0, 0) & A_CHARTEXT) == 'a');
    FILE *f = fopen("/tmp/essai_vi.win", "w");
    V(putwin(x, f) == OK);
    fclose(f);
    f = fopen("/tmp/essai_vi.win", "r");
    WINDOW *z = getwin(f);
    fclose(f);
    V(z && mvwinch(z, 3, 0) == 'z' && mvwinch(z, 0, 0) == mvwinch(x, 0, 0));
    V(scr_dump("/tmp/essai_vi.win") == OK && scr_restore("/tmp/essai_vi.win") == OK);
    WINDOW *tampon = newpad(50, 100), *sous = subpad(tampon, 2, 2, 10, 10);
    V(tampon && sous && wrefresh(tampon) == ERR);
    mvwaddstr(tampon, 30, 50, "tampon");
    V(prefresh(tampon, 30, 50, 10, 10, 11, 20) == OK);
    V(mvwin(tampon, 0, 0) == ERR && pechochar(tampon, '!') == OK);
    V(!strcmp(unctrl(1), "^A") && !strcmp(unctrl('a'), "a") && !strcmp(keyname(KEY_F(5)), "KEY_F(5)") && !strcmp(keyname(KEY_UP), "KEY_UP"));
    V(!strcmp(termname(), "vt100") && *longname() && has_il());
    V((termattrs() & (A_BOLD | A_REVERSE)) == (A_BOLD | A_REVERSE) && has_key(KEY_F(1)));
    V(slk_set(1, "  Aide", 0) == OK && !strcmp(slk_label(1), "Aide") && slk_set(9, "x", 0) == ERR && slk_refresh() == OK);
    V(start_color() == ERR || COLORS == 8);
    /* saisie : touches de fonction, chaines et nombres */
    int n = 0;
    char mot[16];
    keypad(stdscr, TRUE);
    cbreak(); noecho();
    write(ent[1], "\033OP\033[15~\033[A", 12);
    V(getch() == KEY_F(1) && getch() == KEY_F(5) && getch() == KEY_UP);
    V(ungetch('k') == OK && getch() == 'k');
    write(ent[1], "salux\177t\n", 8);
    V(getnstr(mot, 10) == OK && !strcmp(mot, "salut"));
    write(ent[1], "42 oui\n", 7);
    V(mvscanw(5, 0, "%d %s", &n, mot) == 2 && n == 42 && !strcmp(mot, "oui"));
    timeout(0);
    V(getch() == ERR);
    V(isendwin() == 0 && endwin() == OK && isendwin() != 0);
    delscreen(sc);
    fclose(sortie); fclose(entree); close(ent[1]);
    V(strstr(lit(S), "Aide") != NULL);
    unlink("/tmp/essai_vi.win");
}
/* les options et codes de sortie des utilitaires */
static void utilitaires(void)
{
    static char *s[] = { "tput", "-Tvt100", "-S", 0 };
    V(!lance(s, "clear\ncup 1 1\n") && strstr(lit(S), "\033[2;2H"));
    static char *am[] = { "tput", "-Tvt100", "am", 0 }, *xm[] = { "tput", "-Tvt100", "hc", 0 }, *cs[] = { "tput", "-Tdumb", "cup", 0 },
                *ln[] = { "tput", "-Tvt100", "longname", 0 }, *nu[] = { "tput", 0 }, *nn[] = { "tput", "-Tvt100", "xmc", 0 };
    V(lance(am, "") == 0 && lance(xm, "") == 1 && lance(cs, "") == 1 && lance(nu, "") == 2 && lance(nn, "") == 255);
    V(!lance(ln, "") && *lit(S));
    static char *tb[] = { "tabs", "-Tvt100", "5", 0 }, *t0[] = { "tabs", "-Tvt100", "-0", 0 };
    V(!lance(tb, "") && strstr(lit(S), "\033[3g    \033H\r"));
    V(!lance(t0, "") && strstr(lit(S), "\033[3g") && !strstr(lit(S), "\033H"));
    ecrit(F, "base|socle,\n\tam, cols#80, bel=^G,\nfils|derive,\n\tcols#132, am@, use=base,\n");
    static char *tic[] = { "tic", "-o", "/tmp/ti", F, 0 };
    V(!lance(tic, ""));
    setenv("TERMINFO", "/tmp/ti", 1);
    static char *u1[] = { "untic", "fils", 0 }, *u2[] = { "untic", "-f", "/tmp/ti/f/fils", 0 };
    V(!lance(u1, "") && strstr(lit(S), "cols#132") && strstr(lit(S), "bel=^G") && !strstr(lit(S), "am,"));
    V(!lance(u2, "") && strstr(lit(S), "cols#132"));
    static char *iu[] = { "infocmp", "-1", "-u", "fils", "base", 0 };
    V(!lance(iu, "") && strstr(lit(S), "\tcols#132,\n") && strstr(lit(S), "\tam@,\n") && strstr(lit(S), "use=base,") && !strstr(lit(S), "bel="));
    static char *ic[] = { "infocmp", "-c", "fils", "base", 0 }, *il[] = { "infocmp", "-L", "-1", "base", 0 }, *in[] = { "infocmp", "-n", "-1", "fils", "base", 0 };
    V(!lance(ic, "") && strstr(lit(S), "bel=^G") && !strstr(lit(S), "cols#"));
    V(!lance(il, "") && strstr(lit(S), "\tauto_left_margin") == 0 && strstr(lit(S), "columns#80") && strstr(lit(S), "bell=^G"));
    V(!lance(in, "") && strstr(lit(S), "\tbw,\n") && !strstr(lit(S), "\tbel,"));
    unsetenv("TERMINFO");
    unlink("/tmp/ti/f/fils"); unlink("/tmp/ti/b/base"); rmdir("/tmp/ti/f"); rmdir("/tmp/ti/b"); rmdir("/tmp/ti");
    V(setupterm("vt100", 1, NULL) == OK && columns > 0 && auto_right_margin == 1 && !strcmp(cursor_address, tigetstr("cup")));
    V(!strcmp(tiparm(cursor_address, 0L, 0L), "\033[1;1H"));
    setenv("LINES", "11", 1);
    V(setupterm("vt100", 1, NULL) == OK && lines == 11);
    use_env(FALSE);
    V(setupterm("vt100", 1, NULL) == OK && lines == 24);
    use_env(TRUE); unsetenv("LINES");
}
int main(void)
{
    alarm(60);
    setenv("TERM", "vt100", 1);
    unsetenv("EXINIT"); setenv("HOME", "/tmp", 1);
    mode_vi();
    mode_ex();
    terminaux();
    ecran();
    curses_etendu();
    utilitaires();
    unlink(F); unlink(S);
    printf("essai_vi : %d/%d\n", nombre - fautes, nombre);
    return fautes != 0;
}
