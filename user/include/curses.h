/* curses pour caracteres simples */
#ifndef CURSES_H
#define CURSES_H
#include "libc.h"
#include "posix.h"
#include <stdarg.h>
#ifndef OK
#define OK 0
#define ERR (-1)
#endif
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
typedef unsigned chtype;
typedef unsigned attr_t;
#ifndef __cplusplus
#define bool _Bool
#endif
typedef struct fenetre {
    int ly, lx, by, bx, cy, cx;          /* taille, position a l'ecran, curseur */
    chtype **l;                          /* lignes (partagees avec la fenetre mere pour une sous-fenetre) */
    chtype attr, fond;
    int clear, scroll, keypad, delai, leave, fille, haut, bas;
    int tampon, hors_marge, immediat, synchro, notimeout, idl;
    int par_y, par_x;                    /* place dans la fenetre mere */
    struct fenetre *mere;
    chtype **vue;                        /* le contenu au dernier rafraichissement */
    char *marque;                        /* lignes declarees modifiees */
} WINDOW;
typedef struct ecran SCREEN;
extern WINDOW *stdscr, *curscr;
extern int LINES, COLS, COLORS, COLOR_PAIRS, TABSIZE;
#define A_CHARTEXT  0xffu
#define A_COLOR     0xff00u
#define A_NORMAL    0u
#define A_STANDOUT  0x10000u
#define A_UNDERLINE 0x20000u
#define A_REVERSE   0x40000u
#define A_BOLD      0x80000u
#define A_BLINK     0x100000u
#define A_DIM       0x200000u
#define A_ALTCHARSET 0x400000u
#define A_INVIS     0x800000u
#define A_PROTECT   0x1000000u
#define A_ATTRIBUTES (~A_CHARTEXT)
#define WA_ALTCHARSET A_ALTCHARSET
#define WA_BLINK A_BLINK
#define WA_BOLD A_BOLD
#define WA_DIM A_DIM
#define WA_INVIS A_INVIS
#define WA_PROTECT A_PROTECT
#define WA_REVERSE A_REVERSE
#define WA_STANDOUT A_STANDOUT
#define WA_UNDERLINE A_UNDERLINE
#define WA_HORIZONTAL 0x2000000u
#define WA_LEFT 0x4000000u
#define WA_LOW 0x8000000u
#define WA_RIGHT 0x10000000u
#define WA_TOP 0x20000000u
#define WA_VERTICAL 0x40000000u
#define COLOR_PAIR(n) ((chtype)(n) << 8)
#define PAIR_NUMBER(a) (((a) & A_COLOR) >> 8)
enum { COLOR_BLACK, COLOR_RED, COLOR_GREEN, COLOR_YELLOW, COLOR_BLUE, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE };
/* dessin : lettres du jeu graphique VT100 */
#define __ACS(c) (A_ALTCHARSET | (chtype)(c))
#define ACS_ULCORNER __ACS('l')
#define ACS_LLCORNER __ACS('m')
#define ACS_URCORNER __ACS('k')
#define ACS_LRCORNER __ACS('j')
#define ACS_LTEE __ACS('t')
#define ACS_RTEE __ACS('u')
#define ACS_BTEE __ACS('v')
#define ACS_TTEE __ACS('w')
#define ACS_HLINE __ACS('q')
#define ACS_VLINE __ACS('x')
#define ACS_PLUS __ACS('n')
#define ACS_S1 __ACS('o')
#define ACS_S9 __ACS('s')
#define ACS_DIAMOND __ACS('`')
#define ACS_CKBOARD __ACS('a')
#define ACS_DEGREE __ACS('f')
#define ACS_PLMINUS __ACS('g')
#define ACS_BULLET __ACS('~')
#define ACS_LARROW __ACS(',')
#define ACS_RARROW __ACS('+')
#define ACS_DARROW __ACS('.')
#define ACS_UARROW __ACS('-')
#define ACS_BOARD __ACS('h')
#define ACS_LANTERN __ACS('i')
#define ACS_BLOCK __ACS('0')
#define KEY_CODE_YES 0400
#define KEY_BREAK 0401
#define KEY_F0 0410
#define KEY_F(n) (KEY_F0 + (n))
#define KEY_RESET 01000
#define KEY_SRESET 01001
#define KEY_RESIZE 01002
#define KEY_DOWN 336
#define KEY_UP 337
#define KEY_LEFT 338
#define KEY_RIGHT 339
#define KEY_HOME 340
#define KEY_BACKSPACE 341
#define KEY_DL 342
#define KEY_IL 343
#define KEY_DC 344
#define KEY_IC 345
#define KEY_EIC 346
#define KEY_CLEAR 347
#define KEY_EOS 348
#define KEY_EOL 349
#define KEY_SF 350
#define KEY_SR 351
#define KEY_NPAGE 352
#define KEY_PPAGE 353
#define KEY_STAB 354
#define KEY_CTAB 355
#define KEY_CATAB 356
#define KEY_ENTER 357
#define KEY_LL 358
#define KEY_A1 359
#define KEY_A3 360
#define KEY_B2 361
#define KEY_C1 362
#define KEY_C3 363
#define KEY_BTAB 364
#define KEY_BEG 365
#define KEY_CANCEL 366
#define KEY_CLOSE 367
#define KEY_COMMAND 368
#define KEY_COPY 369
#define KEY_CREATE 370
#define KEY_END 371
#define KEY_EXIT 372
#define KEY_FIND 373
#define KEY_HELP 374
#define KEY_MARK 375
#define KEY_MESSAGE 376
#define KEY_MOVE 377
#define KEY_NEXT 378
#define KEY_OPEN 379
#define KEY_OPTIONS 380
#define KEY_PREVIOUS 381
#define KEY_PRINT 382
#define KEY_REDO 383
#define KEY_REFERENCE 384
#define KEY_REFRESH 385
#define KEY_REPLACE 386
#define KEY_RESTART 387
#define KEY_RESUME 388
#define KEY_SAVE 389
#define KEY_SBEG 390
#define KEY_SCANCEL 391
#define KEY_SCOMMAND 392
#define KEY_SCOPY 393
#define KEY_SCREATE 394
#define KEY_SDC 395
#define KEY_SDL 396
#define KEY_SELECT 397
#define KEY_SEND 398
#define KEY_SEOL 399
#define KEY_SEXIT 400
#define KEY_SFIND 401
#define KEY_SHELP 402
#define KEY_SHOME 403
#define KEY_SIC 404
#define KEY_SLEFT 405
#define KEY_SMESSAGE 406
#define KEY_SMOVE 407
#define KEY_SNEXT 408
#define KEY_SOPTIONS 409
#define KEY_SPREVIOUS 410
#define KEY_SPRINT 411
#define KEY_SREDO 412
#define KEY_SREPLACE 413
#define KEY_SRIGHT 414
#define KEY_SRSUME 415
#define KEY_SSAVE 416
#define KEY_SSUSPEND 417
#define KEY_SUNDO 418
#define KEY_SUSPEND 419
#define KEY_UNDO 420
/* formes derivees */
int waddch(WINDOW *, chtype c);
int addch(chtype c);
int mvaddch(int, int, chtype c);
int mvwaddch(WINDOW *, int, int, chtype c);
int waddchstr(WINDOW *, const chtype *s);
int addchstr(const chtype *s);
int mvaddchstr(int, int, const chtype *s);
int mvwaddchstr(WINDOW *, int, int, const chtype *s);
int waddchnstr(WINDOW *, const chtype *s, int n);
int addchnstr(const chtype *s, int n);
int mvaddchnstr(int, int, const chtype *s, int n);
int mvwaddchnstr(WINDOW *, int, int, const chtype *s, int n);
int waddstr(WINDOW *, const char *s);
int addstr(const char *s);
int mvaddstr(int, int, const char *s);
int mvwaddstr(WINDOW *, int, int, const char *s);
int waddnstr(WINDOW *, const char *s, int n);
int addnstr(const char *s, int n);
int mvaddnstr(int, int, const char *s, int n);
int mvwaddnstr(WINDOW *, int, int, const char *s, int n);
chtype winch(WINDOW *);
chtype inch(void);
chtype mvinch(int, int);
chtype mvwinch(WINDOW *, int, int);
int winchstr(WINDOW *, chtype *s);
int inchstr(chtype *s);
int mvinchstr(int, int, chtype *s);
int mvwinchstr(WINDOW *, int, int, chtype *s);
int winchnstr(WINDOW *, chtype *s, int n);
int inchnstr(chtype *s, int n);
int mvinchnstr(int, int, chtype *s, int n);
int mvwinchnstr(WINDOW *, int, int, chtype *s, int n);
int winstr(WINDOW *, char *s);
int instr(char *s);
int mvinstr(int, int, char *s);
int mvwinstr(WINDOW *, int, int, char *s);
int winnstr(WINDOW *, char *s, int n);
int innstr(char *s, int n);
int mvinnstr(int, int, char *s, int n);
int mvwinnstr(WINDOW *, int, int, char *s, int n);
int winsch(WINDOW *, chtype c);
int insch(chtype c);
int mvinsch(int, int, chtype c);
int mvwinsch(WINDOW *, int, int, chtype c);
int winsstr(WINDOW *, const char *s);
int insstr(const char *s);
int mvinsstr(int, int, const char *s);
int mvwinsstr(WINDOW *, int, int, const char *s);
int winsnstr(WINDOW *, const char *s, int n);
int insnstr(const char *s, int n);
int mvinsnstr(int, int, const char *s, int n);
int mvwinsnstr(WINDOW *, int, int, const char *s, int n);
int wdelch(WINDOW *);
int delch(void);
int mvdelch(int, int);
int mvwdelch(WINDOW *, int, int);
int wgetch(WINDOW *);
int getch(void);
int mvgetch(int, int);
int mvwgetch(WINDOW *, int, int);
int wgetstr(WINDOW *, char *s);
int getstr(char *s);
int mvgetstr(int, int, char *s);
int mvwgetstr(WINDOW *, int, int, char *s);
int wgetnstr(WINDOW *, char *s, int n);
int getnstr(char *s, int n);
int mvgetnstr(int, int, char *s, int n);
int mvwgetnstr(WINDOW *, int, int, char *s, int n);
int whline(WINDOW *, chtype c, int n);
int hline(chtype c, int n);
int mvhline(int, int, chtype c, int n);
int mvwhline(WINDOW *, int, int, chtype c, int n);
int wvline(WINDOW *, chtype c, int n);
int vline(chtype c, int n);
int mvvline(int, int, chtype c, int n);
int mvwvline(WINDOW *, int, int, chtype c, int n);
int wchgat(WINDOW *, int n, attr_t a, short paire, const void *o);
int chgat(int n, attr_t a, short paire, const void *o);
int mvchgat(int, int, int n, attr_t a, short paire, const void *o);
int mvwchgat(WINDOW *, int, int, int n, attr_t a, short paire, const void *o);
int wmove(WINDOW *, int y_, int x_);
int move(int y_, int x_);
int wechochar(WINDOW *, chtype c);
int echochar(chtype c);
int wattron(WINDOW *, int a);
int attron(int a);
int wattroff(WINDOW *, int a);
int attroff(int a);
int wattrset(WINDOW *, int a);
int attrset(int a);
int wattr_on(WINDOW *, attr_t a, void *o);
int attr_on(attr_t a, void *o);
int wattr_off(WINDOW *, attr_t a, void *o);
int attr_off(attr_t a, void *o);
int wattr_set(WINDOW *, attr_t a, short paire, void *o);
int attr_set(attr_t a, short paire, void *o);
int wattr_get(WINDOW *, attr_t *a, short *paire, void *o);
int attr_get(attr_t *a, short *paire, void *o);
int wcolor_set(WINDOW *, short paire, void *o);
int color_set(short paire, void *o);
int wstandout(WINDOW *);
int standout(void);
int wstandend(WINDOW *);
int standend(void);
int werase(WINDOW *);
int erase(void);
int wclear(WINDOW *);
int clear(void);
int wclrtoeol(WINDOW *);
int clrtoeol(void);
int wclrtobot(WINDOW *);
int clrtobot(void);
int winsertln(WINDOW *);
int insertln(void);
int wdeleteln(WINDOW *);
int deleteln(void);
int winsdelln(WINDOW *, int n);
int insdelln(int n);
int wscrl(WINDOW *, int n);
int scrl(int n);
int wsetscrreg(WINDOW *, int h, int b);
int setscrreg(int h, int b);
int wrefresh(WINDOW *);
int refresh(void);
int wborder(WINDOW *, chtype a, chtype b, chtype c, chtype d, chtype e, chtype f, chtype g, chtype h);
int border(chtype a, chtype b, chtype c, chtype d, chtype e, chtype f, chtype g, chtype h);
int wbkgd(WINDOW *, chtype c);
int bkgd(chtype c);
void wbkgdset(WINDOW *, chtype c);
void bkgdset(chtype c);
void wtimeout(WINDOW *, int ms);
void timeout(int ms);
WINDOW *initscr(void);
SCREEN *newterm(const char *, FILE *, FILE *), *set_term(SCREEN *);
void delscreen(SCREEN *);
int endwin(void); bool isendwin(void);
WINDOW *newwin(int, int, int, int), *newpad(int, int), *subwin(WINDOW *, int, int, int, int), *derwin(WINDOW *, int, int, int, int);
WINDOW *subpad(WINDOW *, int, int, int, int), *dupwin(WINDOW *), *getwin(FILE *);
int delwin(WINDOW *), mvwin(WINDOW *, int, int), mvderwin(WINDOW *, int, int), putwin(WINDOW *, FILE *);
int scr_dump(const char *), scr_restore(const char *), scr_init(const char *), scr_set(const char *);
int copywin(const WINDOW *, WINDOW *, int, int, int, int, int, int, int), overlay(const WINDOW *, WINDOW *), overwrite(const WINDOW *, WINDOW *);
int touchwin(WINDOW *), untouchwin(WINDOW *), touchline(WINDOW *, int, int), wtouchln(WINDOW *, int, int, int), wredrawln(WINDOW *, int, int), redrawwin(WINDOW *);
bool is_linetouched(WINDOW *, int), is_wintouched(WINDOW *);
void wsyncup(WINDOW *), wcursyncup(WINDOW *), wsyncdown(WINDOW *); int syncok(WINDOW *, bool);
int wrefresh(WINDOW *), wnoutrefresh(WINDOW *), doupdate(void), clearok(WINDOW *, bool), leaveok(WINDOW *, bool), idlok(WINDOW *, bool);
void idcok(WINDOW *, bool), immedok(WINDOW *, bool);
int prefresh(WINDOW *, int, int, int, int, int, int), pnoutrefresh(WINDOW *, int, int, int, int, int, int), pechochar(WINDOW *, chtype);
int scroll(WINDOW *), scrollok(WINDOW *, bool);
int box(WINDOW *, chtype, chtype);
int printw(const char *, ...), wprintw(WINDOW *, const char *, ...), mvprintw(int, int, const char *, ...), mvwprintw(WINDOW *, int, int, const char *, ...);
int scanw(const char *, ...), wscanw(WINDOW *, const char *, ...), mvscanw(int, int, const char *, ...), mvwscanw(WINDOW *, int, int, const char *, ...);
int vw_printw(WINDOW *, const char *, va_list), vw_scanw(WINDOW *, const char *, va_list);
int ungetch(int), flushinp(void), has_key(int);
int cbreak(void), nocbreak(void), raw(void), noraw(void), echo(void), noecho(void), nl(void), nonl(void), halfdelay(int);
int keypad(WINDOW *, bool), nodelay(WINDOW *, bool), notimeout(WINDOW *, bool), intrflush(WINDOW *, bool), meta(WINDOW *, bool);
void wtimeout(WINDOW *, int), qiflush(void), noqiflush(void), filter(void), use_env(bool);
int typeahead(int), curs_set(int), beep(void), flash(void), napms(int), delay_output(int);
int def_prog_mode(void), reset_prog_mode(void), def_shell_mode(void), reset_shell_mode(void), savetty(void), resetty(void);
int ripoffline(int, int (*)(WINDOW *, int));
int has_colors(void), can_change_color(void), start_color(void), init_pair(short, short, short), pair_content(short, short *, short *);
int init_color(short, short, short, short), color_content(short, short *, short *, short *);
int baudrate(void), has_ic(void), has_il(void), mvcur(int, int, int, int);
char erasechar(void), killchar(void);
char *longname(void), *termname(void), *unctrl(chtype), *keyname(int);
chtype termattrs(void), getbkgd(WINDOW *);
int vidattr(chtype), vidputs(chtype, int (*)(int)), vid_attr(attr_t, short, void *), vid_puts(attr_t, short, void *, int (*)(int));
int slk_init(int), slk_set(int, const char *, int), slk_refresh(void), slk_noutrefresh(void), slk_clear(void), slk_restore(void), slk_touch(void), slk_color(short);
char *slk_label(int);
int slk_attron(chtype), slk_attroff(chtype), slk_attrset(chtype), slk_attr_on(attr_t, void *), slk_attr_off(attr_t, void *), slk_attr_set(attr_t, short, void *);
int slk_attr(void);
#define getyx(w, y, x) ((y) = (w)->cy, (x) = (w)->cx)
#define getmaxyx(w, y, x) ((y) = (w)->ly, (x) = (w)->lx)
#define getbegyx(w, y, x) ((y) = (w)->by, (x) = (w)->bx)
#define getparyx(w, y, x) ((y) = (w)->mere ? (w)->par_y : -1, (x) = (w)->mere ? (w)->par_x : -1)
#endif
