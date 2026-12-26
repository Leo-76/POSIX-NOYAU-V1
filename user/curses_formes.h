int addch(chtype c) { return waddch(stdscr, c); }
int mvaddch(int y, int x, chtype c) { return wmove(stdscr, y, x) ? ERR : waddch(stdscr, c); }
int mvwaddch(WINDOW *w, int y, int x, chtype c) { return wmove(w, y, x) ? ERR : waddch(w, c); }
int addchstr(const chtype *s) { return waddchstr(stdscr, s); }
int mvaddchstr(int y, int x, const chtype *s) { return wmove(stdscr, y, x) ? ERR : waddchstr(stdscr, s); }
int mvwaddchstr(WINDOW *w, int y, int x, const chtype *s) { return wmove(w, y, x) ? ERR : waddchstr(w, s); }
int addchnstr(const chtype *s, int n) { return waddchnstr(stdscr, s, n); }
int mvaddchnstr(int y, int x, const chtype *s, int n) { return wmove(stdscr, y, x) ? ERR : waddchnstr(stdscr, s, n); }
int mvwaddchnstr(WINDOW *w, int y, int x, const chtype *s, int n) { return wmove(w, y, x) ? ERR : waddchnstr(w, s, n); }
int addstr(const char *s) { return waddstr(stdscr, s); }
int mvaddstr(int y, int x, const char *s) { return wmove(stdscr, y, x) ? ERR : waddstr(stdscr, s); }
int mvwaddstr(WINDOW *w, int y, int x, const char *s) { return wmove(w, y, x) ? ERR : waddstr(w, s); }
int addnstr(const char *s, int n) { return waddnstr(stdscr, s, n); }
int mvaddnstr(int y, int x, const char *s, int n) { return wmove(stdscr, y, x) ? ERR : waddnstr(stdscr, s, n); }
int mvwaddnstr(WINDOW *w, int y, int x, const char *s, int n) { return wmove(w, y, x) ? ERR : waddnstr(w, s, n); }
chtype inch(void) { return winch(stdscr); }
chtype mvinch(int y, int x) { return wmove(stdscr, y, x) ? (chtype)ERR : winch(stdscr); }
chtype mvwinch(WINDOW *w, int y, int x) { return wmove(w, y, x) ? (chtype)ERR : winch(w); }
int inchstr(chtype *s) { return winchstr(stdscr, s); }
int mvinchstr(int y, int x, chtype *s) { return wmove(stdscr, y, x) ? ERR : winchstr(stdscr, s); }
int mvwinchstr(WINDOW *w, int y, int x, chtype *s) { return wmove(w, y, x) ? ERR : winchstr(w, s); }
int inchnstr(chtype *s, int n) { return winchnstr(stdscr, s, n); }
int mvinchnstr(int y, int x, chtype *s, int n) { return wmove(stdscr, y, x) ? ERR : winchnstr(stdscr, s, n); }
int mvwinchnstr(WINDOW *w, int y, int x, chtype *s, int n) { return wmove(w, y, x) ? ERR : winchnstr(w, s, n); }
int instr(char *s) { return winstr(stdscr, s); }
int mvinstr(int y, int x, char *s) { return wmove(stdscr, y, x) ? ERR : winstr(stdscr, s); }
int mvwinstr(WINDOW *w, int y, int x, char *s) { return wmove(w, y, x) ? ERR : winstr(w, s); }
int innstr(char *s, int n) { return winnstr(stdscr, s, n); }
int mvinnstr(int y, int x, char *s, int n) { return wmove(stdscr, y, x) ? ERR : winnstr(stdscr, s, n); }
int mvwinnstr(WINDOW *w, int y, int x, char *s, int n) { return wmove(w, y, x) ? ERR : winnstr(w, s, n); }
int insch(chtype c) { return winsch(stdscr, c); }
int mvinsch(int y, int x, chtype c) { return wmove(stdscr, y, x) ? ERR : winsch(stdscr, c); }
int mvwinsch(WINDOW *w, int y, int x, chtype c) { return wmove(w, y, x) ? ERR : winsch(w, c); }
int insstr(const char *s) { return winsstr(stdscr, s); }
int mvinsstr(int y, int x, const char *s) { return wmove(stdscr, y, x) ? ERR : winsstr(stdscr, s); }
int mvwinsstr(WINDOW *w, int y, int x, const char *s) { return wmove(w, y, x) ? ERR : winsstr(w, s); }
int insnstr(const char *s, int n) { return winsnstr(stdscr, s, n); }
int mvinsnstr(int y, int x, const char *s, int n) { return wmove(stdscr, y, x) ? ERR : winsnstr(stdscr, s, n); }
int mvwinsnstr(WINDOW *w, int y, int x, const char *s, int n) { return wmove(w, y, x) ? ERR : winsnstr(w, s, n); }
int delch(void) { return wdelch(stdscr); }
int mvdelch(int y, int x) { return wmove(stdscr, y, x) ? ERR : wdelch(stdscr); }
int mvwdelch(WINDOW *w, int y, int x) { return wmove(w, y, x) ? ERR : wdelch(w); }
int getch(void) { return wgetch(stdscr); }
int mvgetch(int y, int x) { return wmove(stdscr, y, x) ? ERR : wgetch(stdscr); }
int mvwgetch(WINDOW *w, int y, int x) { return wmove(w, y, x) ? ERR : wgetch(w); }
int getstr(char *s) { return wgetstr(stdscr, s); }
int mvgetstr(int y, int x, char *s) { return wmove(stdscr, y, x) ? ERR : wgetstr(stdscr, s); }
int mvwgetstr(WINDOW *w, int y, int x, char *s) { return wmove(w, y, x) ? ERR : wgetstr(w, s); }
int getnstr(char *s, int n) { return wgetnstr(stdscr, s, n); }
int mvgetnstr(int y, int x, char *s, int n) { return wmove(stdscr, y, x) ? ERR : wgetnstr(stdscr, s, n); }
int mvwgetnstr(WINDOW *w, int y, int x, char *s, int n) { return wmove(w, y, x) ? ERR : wgetnstr(w, s, n); }
int hline(chtype c, int n) { return whline(stdscr, c, n); }
int mvhline(int y, int x, chtype c, int n) { return wmove(stdscr, y, x) ? ERR : whline(stdscr, c, n); }
int mvwhline(WINDOW *w, int y, int x, chtype c, int n) { return wmove(w, y, x) ? ERR : whline(w, c, n); }
int vline(chtype c, int n) { return wvline(stdscr, c, n); }
int mvvline(int y, int x, chtype c, int n) { return wmove(stdscr, y, x) ? ERR : wvline(stdscr, c, n); }
int mvwvline(WINDOW *w, int y, int x, chtype c, int n) { return wmove(w, y, x) ? ERR : wvline(w, c, n); }
int chgat(int n, attr_t a, short paire, const void *o) { return wchgat(stdscr, n, a, paire, o); }
int mvchgat(int y, int x, int n, attr_t a, short paire, const void *o) { return wmove(stdscr, y, x) ? ERR : wchgat(stdscr, n, a, paire, o); }
int mvwchgat(WINDOW *w, int y, int x, int n, attr_t a, short paire, const void *o) { return wmove(w, y, x) ? ERR : wchgat(w, n, a, paire, o); }
int move(int y_, int x_) { return wmove(stdscr, y_, x_); }
int echochar(chtype c) { return wechochar(stdscr, c); }
int attron(int a) { return wattron(stdscr, a); }
int attroff(int a) { return wattroff(stdscr, a); }
int attrset(int a) { return wattrset(stdscr, a); }
int attr_on(attr_t a, void *o) { return wattr_on(stdscr, a, o); }
int attr_off(attr_t a, void *o) { return wattr_off(stdscr, a, o); }
int attr_set(attr_t a, short paire, void *o) { return wattr_set(stdscr, a, paire, o); }
int attr_get(attr_t *a, short *paire, void *o) { return wattr_get(stdscr, a, paire, o); }
int color_set(short paire, void *o) { return wcolor_set(stdscr, paire, o); }
int standout(void) { return wstandout(stdscr); }
int standend(void) { return wstandend(stdscr); }
int erase(void) { return werase(stdscr); }
int clear(void) { return wclear(stdscr); }
int clrtoeol(void) { return wclrtoeol(stdscr); }
int clrtobot(void) { return wclrtobot(stdscr); }
int insertln(void) { return winsertln(stdscr); }
int deleteln(void) { return wdeleteln(stdscr); }
int insdelln(int n) { return winsdelln(stdscr, n); }
int scrl(int n) { return wscrl(stdscr, n); }
int setscrreg(int h, int b) { return wsetscrreg(stdscr, h, b); }
int refresh(void) { return wrefresh(stdscr); }
int border(chtype a, chtype b, chtype c, chtype d, chtype e, chtype f, chtype g, chtype h) { return wborder(stdscr, a, b, c, d, e, f, g, h); }
int bkgd(chtype c) { return wbkgd(stdscr, c); }
void bkgdset(chtype c) { wbkgdset(stdscr, c); }
void timeout(int ms) { wtimeout(stdscr, ms); }
