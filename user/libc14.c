/* curses : les fenetres sont composees dans une image voulue, comparee a l'image affichee */
#include <libc.h>
#include <curses.h>
#include <term.h>
#include <fcntl.h>
#include <poll.h>

WINDOW *stdscr, *curscr;
int LINES, COLS, COLORS, COLOR_PAIRS, TABSIZE = 8;

/* tout ce qui appartient a un ecran : set_term echange cet etat */
struct ecran {
    WINDOW *std, *cour, *voulu, *slk_fen;
    TERMINAL *term;
    struct termios du_shell, du_prog, garde;
    int e, s;                                   /* descripteurs d'entree et de sortie */
    int fini, visible, pos_y, pos_x, echo_mode, demi, lignes, colonnes, marge, couleurs, npaires;
    chtype attr;
    short paires[64][2];
    int attente[64], n_attente;
};
static struct ecran unique = { .s = 1, .fini = 1, .visible = 1, .pos_y = -1, .echo_mode = 1 };
static struct ecran *E = &unique;
static char sortie[4096];
static int nsortie;
static int filtre_une_ligne;
static struct { int ligne; int (*f)(WINDOW *, int); } retirees[5];
static int nretirees, slk_format = -1;
static char slk_texte[12][9];
static int slk_cadrage[12];
static chtype slk_a = A_REVERSE;

static void vide_sortie(void) { if (nsortie) write(E->s, sortie, nsortie); nsortie = 0; }
static int emet(int c) { if (nsortie == sizeof sortie) vide_sortie(); sortie[nsortie++] = c; return c; }
static const char *cap(const char *n) { char *s = tigetstr(n); return s && s != (char *)-1 ? s : NULL; }
static void envoie(const char *n) { const char *s = cap(n); if (s) tputs(s, 1, emet); }
static void envoie2(const char *n, long a, long b) { const char *s = cap(n); if (s) tputs(tparm(s, a, b, 0L, 0L, 0L, 0L, 0L, 0L, 0L), 1, emet); }
static void mode(void) { tcsetattr(E->e, TCSADRAIN, &E->du_prog); }

/* ---------- fenetres ---------- */
static WINDOW *cree(int ly, int lx, int by, int bx)
{
    WINDOW *w = calloc(1, sizeof *w);
    if (!w) return NULL;
    w->ly = ly; w->lx = lx; w->by = by; w->bx = bx; w->delai = -1; w->fond = ' '; w->bas = ly - 1;
    w->l = calloc(ly, sizeof *w->l); w->marque = calloc(ly, 1);
    if (!w->l || !w->marque) { free(w->l); free(w->marque); free(w); return NULL; }
    return w;
}
static WINDOW *cree_pleine(int ly, int lx, int by, int bx)
{
    WINDOW *w = cree(ly, lx, by, bx);
    for (int y = 0; w && y < ly; y++) {
        w->l[y] = malloc(lx * sizeof(chtype));
        if (!w->l[y]) return NULL;
        for (int x = 0; x < lx; x++) w->l[y][x] = ' ';
    }
    return w;
}
WINDOW *newwin(int ly, int lx, int by, int bx)
{
    if (!ly) ly = LINES - by;
    if (!lx) lx = COLS - bx;
    if (ly <= 0 || lx <= 0 || by < 0 || bx < 0) return NULL;
    return cree_pleine(ly, lx, by, bx);
}
WINDOW *newpad(int ly, int lx)
{
    if (ly <= 0 || lx <= 0) return NULL;
    WINDOW *w = cree_pleine(ly, lx, 0, 0);
    if (w) w->tampon = 1;
    return w;
}
WINDOW *derwin(WINDOW *m, int ly, int lx, int y0, int x0)
{
    if (!ly) ly = m->ly - y0;
    if (!lx) lx = m->lx - x0;
    if (ly <= 0 || lx <= 0 || y0 < 0 || x0 < 0 || y0 + ly > m->ly || x0 + lx > m->lx) return NULL;
    WINDOW *w = cree(ly, lx, m->by + y0, m->bx + x0);
    if (!w) return NULL;
    w->fille = 1; w->attr = m->attr; w->fond = m->fond; w->mere = m; w->par_y = y0; w->par_x = x0; w->tampon = m->tampon;
    for (int y = 0; y < ly; y++) w->l[y] = m->l[y0 + y] + x0;
    return w;
}
WINDOW *subwin(WINDOW *m, int ly, int lx, int by, int bx) { return derwin(m, ly, lx, by - m->by, bx - m->bx); }
WINDOW *subpad(WINDOW *m, int ly, int lx, int y, int x) { return m->tampon ? derwin(m, ly, lx, y, x) : NULL; }
int mvderwin(WINDOW *w, int y0, int x0)
{
    WINDOW *m = w->mere;
    if (!m || y0 < 0 || x0 < 0 || y0 + w->ly > m->ly || x0 + w->lx > m->lx) return ERR;
    w->par_y = y0; w->par_x = x0;
    for (int y = 0; y < w->ly; y++) w->l[y] = m->l[y0 + y] + x0;
    return OK;
}
WINDOW *dupwin(WINDOW *m)
{
    WINDOW *w = cree_pleine(m->ly, m->lx, m->by, m->bx);
    if (!w) return NULL;
    for (int y = 0; y < m->ly; y++) memcpy(w->l[y], m->l[y], m->lx * sizeof(chtype));
    w->cy = m->cy; w->cx = m->cx; w->attr = m->attr; w->fond = m->fond; w->scroll = m->scroll; w->keypad = m->keypad;
    w->delai = m->delai; w->leave = m->leave; w->haut = m->haut; w->bas = m->bas; w->tampon = m->tampon;
    return w;
}
int delwin(WINDOW *w)
{
    if (!w) return ERR;
    if (!w->fille) for (int y = 0; y < w->ly; y++) free(w->l[y]);
    if (w->vue) { for (int y = 0; y < w->ly; y++) free(w->vue[y]); free(w->vue); }
    free(w->l); free(w->marque); free(w);
    return OK;
}
int mvwin(WINDOW *w, int y, int x) { if (w->tampon || y < 0 || x < 0 || y + w->ly > LINES || x + w->lx > COLS) return ERR; w->by = y; w->bx = x; return OK; }

/* ---------- lignes modifiees ---------- */
int wtouchln(WINDOW *w, int y, int n, int oui)
{
    if (y < 0 || n < 0 || y >= w->ly) return ERR;
    for (; n && y < w->ly; y++, n--) {
        w->marque[y] = oui;
        if (!oui) {                                 /* considerer la ligne comme deja affichee */
            if (!w->vue) w->vue = calloc(w->ly, sizeof *w->vue);
            if (!w->vue) return ERR;
            if (!w->vue[y]) w->vue[y] = malloc(w->lx * sizeof(chtype));
            if (w->vue[y]) memcpy(w->vue[y], w->l[y], w->lx * sizeof(chtype));
        }
    }
    return OK;
}
int touchwin(WINDOW *w) { return wtouchln(w, 0, w->ly, 1); }
int untouchwin(WINDOW *w) { return wtouchln(w, 0, w->ly, 0); }
int touchline(WINDOW *w, int y, int n) { return wtouchln(w, y, n, 1); }
int wredrawln(WINDOW *w, int y, int n)
{
    /* l'ecran est peut-etre abime a cet endroit : oublier ce qui y est affiche */
    for (int i = y; i < y + n && i < w->ly && E->cour; i++) {
        int Y = E->marge + w->by + i;
        if (i >= 0 && Y < E->lignes) for (int x = w->bx; x < w->bx + w->lx && x < E->colonnes; x++) E->cour->l[Y][x] = 0;
    }
    return wtouchln(w, y, n, 1);
}
int redrawwin(WINDOW *w) { return wredrawln(w, 0, w->ly); }
bool is_linetouched(WINDOW *w, int y)
{
    if (y < 0 || y >= w->ly) return 0;
    return w->marque[y] || !w->vue || !w->vue[y] || memcmp(w->vue[y], w->l[y], w->lx * sizeof(chtype));
}
bool is_wintouched(WINDOW *w) { for (int y = 0; y < w->ly; y++) if (is_linetouched(w, y)) return 1; return 0; }
void wsyncup(WINDOW *w) { for (WINDOW *m = w; m->mere; m = m->mere) wtouchln(m->mere, m->par_y, m->ly, 1); }
void wsyncdown(WINDOW *w) { for (WINDOW *m = w; m->mere; m = m->mere) if (is_wintouched(m->mere)) { touchwin(w); return; } }
void wcursyncup(WINDOW *w) { for (WINDOW *m = w; m->mere; m = m->mere) m->mere->cy = m->par_y + m->cy, m->mere->cx = m->par_x + m->cx; }
int syncok(WINDOW *w, bool v) { w->synchro = v; return OK; }

/* ---------- affichage ---------- */
int def_prog_mode(void) { return tcgetattr(E->e, &E->du_prog) ? ERR : OK; }
int def_shell_mode(void) { return tcgetattr(E->e, &E->du_shell) ? ERR : OK; }
int reset_prog_mode(void) { return tcsetattr(E->e, TCSADRAIN, &E->du_prog) ? ERR : OK; }
int reset_shell_mode(void) { return tcsetattr(E->e, TCSADRAIN, &E->du_shell) ? ERR : OK; }
int savetty(void) { return tcgetattr(E->e, &E->garde) ? ERR : OK; }
int resetty(void) { return tcsetattr(E->e, TCSADRAIN, &E->garde) ? ERR : OK; }
static void debut_plein_ecran(void)
{
    mode(); envoie("smcup"); envoie("enacs"); envoie("clear"); E->pos_y = -1; E->attr = 0;
    if (!E->visible) envoie("civis");
    E->fini = 0;
}
/* les attributs demandes, au travers de la fonction d'ecriture donnee */
static int (*ecrivain)(int);
static void ecrit_cap(const char *n, long a) { const char *s = cap(n); if (s) tputs(a >= 0 ? tparm(s, a, 0L, 0L, 0L, 0L, 0L, 0L, 0L, 0L) : s, 1, ecrivain); }
static void pose_attributs(chtype a)
{
    ecrit_cap("sgr0", -1);
    if (a & A_BOLD) ecrit_cap("bold", -1);
    if (a & A_DIM) ecrit_cap("dim", -1);
    if (a & A_BLINK) ecrit_cap("blink", -1);
    if (a & A_INVIS) ecrit_cap("invis", -1);
    if (a & A_PROTECT) ecrit_cap("prot", -1);
    if (a & A_UNDERLINE) ecrit_cap("smul", -1);
    if (a & A_REVERSE) ecrit_cap("rev", -1);
    if (a & A_STANDOUT) ecrit_cap("smso", -1);
    if ((a & A_ALTCHARSET) && cap("acsc")) ecrit_cap("smacs", -1);
    int p = PAIR_NUMBER(a);
    if (E->couleurs && p > 0 && p < 64) ecrit_cap("setaf", E->paires[p][0]), ecrit_cap("setab", E->paires[p][1]);
}
static void attributs(chtype a)
{
    a &= A_ATTRIBUTES;
    if (a == E->attr) return;
    if ((E->attr & A_ALTCHARSET) && !(a & A_ALTCHARSET)) envoie("rmacs");
    ecrivain = emet;
    pose_attributs(a);
    E->attr = a;
}
/* le caractere a envoyer pour une case : le jeu graphique passe par "acsc", sinon par un signe approchant */
static int glyphe(chtype c)
{
    int ch = c & A_CHARTEXT;
    if (!(c & A_ALTCHARSET)) return ch;
    const char *t = cap("acsc");
    for (; t && t[0] && t[1]; t += 2) if (t[0] == ch) return (unsigned char)t[1];
    const char *de = "lmkjtuvwqxnos`afg~,+.-hi0", *vers = "+++++++++-|+--+:'#o<>v^##", *p = strchr(de, ch);
    return p ? vers[p - de] : ch;
}
static void place(int y, int x)
{
    if (y == E->pos_y && x == E->pos_x) return;
    envoie2("cup", y, x);
    E->pos_y = y; E->pos_x = x;
}
static void note_vue(WINDOW *w)
{
    if (!w->vue) w->vue = calloc(w->ly, sizeof *w->vue);
    for (int y = 0; w->vue && y < w->ly; y++) {
        if (!w->vue[y]) w->vue[y] = malloc(w->lx * sizeof(chtype));
        if (w->vue[y]) memcpy(w->vue[y], w->l[y], w->lx * sizeof(chtype));
    }
    memset(w->marque, 0, w->ly);
}
int wnoutrefresh(WINDOW *w)
{
    if (w->tampon || !E->voulu) return ERR;
    int m = w->hors_marge ? 0 : E->marge;
    for (int y = 0; y < w->ly && m + w->by + y < E->lignes; y++)
        for (int x = 0; x < w->lx && w->bx + x < E->colonnes; x++) E->voulu->l[m + w->by + y][w->bx + x] = w->l[y][x];
    if (w->clear) E->cour->clear = 1, w->clear = 0;
    if (!w->leave) { E->voulu->cy = m + w->by + w->cy; E->voulu->cx = w->bx + w->cx; }
    note_vue(w);
    return OK;
}
int pnoutrefresh(WINDOW *p, int py, int px, int sy1, int sx1, int sy2, int sx2)
{
    if (!p->tampon || !E->voulu) return ERR;
    if (py < 0) py = 0;
    if (px < 0) px = 0;
    if (sy1 < 0) sy1 = 0;
    if (sx1 < 0) sx1 = 0;
    if (sy2 >= LINES || sx2 >= COLS || sy2 < sy1 || sx2 < sx1 || py >= p->ly || px >= p->lx) return ERR;
    for (int y = 0; sy1 + y <= sy2 && py + y < p->ly; y++)
        for (int x = 0; sx1 + x <= sx2 && px + x < p->lx; x++) E->voulu->l[E->marge + sy1 + y][sx1 + x] = p->l[py + y][px + x];
    if (p->cy >= py && p->cy - py <= sy2 - sy1 && p->cx >= px && p->cx - px <= sx2 - sx1)
        E->voulu->cy = E->marge + sy1 + p->cy - py, E->voulu->cx = sx1 + p->cx - px;
    note_vue(p);
    return OK;
}
int doupdate(void)
{
    if (!E->voulu) return ERR;
    WINDOW *v_ = E->voulu, *c_ = E->cour;
    if (E->fini) debut_plein_ecran(), c_->clear = 1;
    if (c_->clear) {
        attributs(0); envoie("clear"); E->pos_y = -1;
        for (int y = 0; y < E->lignes; y++) for (int x = 0; x < E->colonnes; x++) c_->l[y][x] = ' ';
        c_->clear = 0;
    }
    for (int y = 0; y < E->lignes; y++) {
        chtype *v = v_->l[y], *c = c_->l[y];
        int fin = E->colonnes, coin = y == E->lignes - 1;
        while (fin > 0 && v[fin - 1] == ' ') fin--;            /* la fin blanche s'efface d'un coup */
        for (int x = 0; x < fin; x++) {
            if (v[x] == c[x] || (coin && x == E->colonnes - 1)) continue;      /* le dernier coin ferait defiler */
            place(y, x); attributs(v[x]);
            emet(glyphe(v[x])); c[x] = v[x];
            if (++E->pos_x >= E->colonnes) E->pos_y = -1;
        }
        int reste = 0;
        for (int x = fin; x < E->colonnes; x++) reste |= c[x] != ' ';
        if (reste) {
            place(y, fin); attributs(0);
            if (cap("el")) { envoie("el"); for (int x = fin; x < E->colonnes; x++) c[x] = ' '; }
            else for (int x = fin; x < E->colonnes - coin; x++) { emet(' '); c[x] = ' '; E->pos_y = -1; }
        }
    }
    attributs(0);
    place(v_->cy, v_->cx);
    vide_sortie();
    return OK;
}
int wrefresh(WINDOW *w)
{
    if (w == curscr) E->cour->clear = 1;
    else if (wnoutrefresh(w) == ERR) return ERR;
    return doupdate();
}
int prefresh(WINDOW *p, int a, int b, int c, int d, int e, int f) { return pnoutrefresh(p, a, b, c, d, e, f) == ERR ? ERR : doupdate(); }
int clearok(WINDOW *w, bool v) { w->clear = v; return OK; }
int leaveok(WINDOW *w, bool v) { w->leave = v; return OK; }
int idlok(WINDOW *w, bool v) { w->idl = v; return OK; }          /* simple autorisation : l'affichage reecrit les cases */
void idcok(WINDOW *w, bool v) { }
void immedok(WINDOW *w, bool v) { w->immediat = v; }
static void apres_ecriture(WINDOW *w) { if (w->synchro) wsyncup(w); if (w->immediat) wrefresh(w); }

/* ---------- ecriture dans les fenetres ---------- */
int wmove(WINDOW *w, int y, int x) { if (y < 0 || x < 0 || y >= w->ly || x >= w->lx) return ERR; w->cy = y; w->cx = x; return OK; }
static chtype habille(WINDOW *w, chtype c)
{
    chtype a = (c & A_ATTRIBUTES) | w->attr;
    if ((c & (A_CHARTEXT | A_ALTCHARSET)) == ' ') c = w->fond & A_CHARTEXT, a |= w->fond & A_ATTRIBUTES;
    else a |= w->fond & A_ATTRIBUTES & ~((a & A_COLOR) ? A_COLOR : 0);
    return (c & A_CHARTEXT) | a;
}
static void blancs(WINDOW *w, int y, int de, int a) { for (int x = de; x < a; x++) w->l[y][x] = w->fond; }
static void decale(WINDOW *w, int haut, int bas, int n)
{
    int h = bas - haut + 1;
    if (n > h) n = h;
    if (n < -h) n = -h;
    if (n > 0) for (int y = haut; y <= bas; y++) { if (y + n <= bas) memcpy(w->l[y], w->l[y + n], w->lx * sizeof(chtype)); else blancs(w, y, 0, w->lx); }
    else for (int y = bas; y >= haut; y--) { if (y + n >= haut) memcpy(w->l[y], w->l[y + n], w->lx * sizeof(chtype)); else blancs(w, y, 0, w->lx); }
}
int wscrl(WINDOW *w, int n) { if (!w->scroll) return ERR; decale(w, w->haut, w->bas, n); apres_ecriture(w); return OK; }
int scroll(WINDOW *w) { return wscrl(w, 1); }
int scrollok(WINDOW *w, bool v) { w->scroll = v; return OK; }
static int a_la_ligne(WINDOW *w)
{
    if (w->cy == w->bas && w->scroll) decale(w, w->haut, w->bas, 1);
    else if (w->cy < w->ly - 1) w->cy++;
    else return ERR;
    w->cx = 0;
    return OK;
}
static int pose(WINDOW *w, chtype c)
{
    unsigned ch = c & A_CHARTEXT;
    if (!(c & A_ALTCHARSET)) {
        if (ch == '\n') { blancs(w, w->cy, w->cx, w->lx); return a_la_ligne(w); }
        if (ch == '\r') { w->cx = 0; return OK; }
        if (ch == '\b') { if (w->cx) w->cx--; return OK; }
        if (ch == '\t') { do { if (pose(w, ' ' | (c & A_ATTRIBUTES)) == ERR) return ERR; } while (w->cx % TABSIZE); return OK; }
        if (ch < 32 || ch == 127) {
            if (pose(w, '^' | (c & A_ATTRIBUTES)) == ERR) return ERR;
            return pose(w, (ch == 127 ? '?' : ch + 64) | (c & A_ATTRIBUTES));
        }
    }
    w->l[w->cy][w->cx] = habille(w, c);
    if (w->cx < w->lx - 1) { w->cx++; return OK; }
    return a_la_ligne(w);
}
int waddch(WINDOW *w, chtype c) { int r = pose(w, c); apres_ecriture(w); return r; }
int wechochar(WINDOW *w, chtype c) { return waddch(w, c) == ERR ? ERR : wrefresh(w); }
int pechochar(WINDOW *p, chtype c) { return waddch(p, c); }
int waddnstr(WINDOW *w, const char *s, int n)
{
    int r = OK;
    for (; *s && n && r == OK; s++, n--) r = pose(w, (unsigned char)*s);
    apres_ecriture(w);
    return r;
}
int waddstr(WINDOW *w, const char *s) { return waddnstr(w, s, -1); }
/* les chaines de chtype s'ecrivent sans deplacer le curseur, jusqu'au bord */
int waddchnstr(WINDOW *w, const chtype *s, int n)
{
    for (int x = w->cx; x < w->lx && n && *s; x++, s++, n--) w->l[w->cy][x] = *s;
    apres_ecriture(w);
    return OK;
}
int waddchstr(WINDOW *w, const chtype *s) { return waddchnstr(w, s, -1); }
chtype winch(WINDOW *w) { return w->l[w->cy][w->cx]; }
int winchnstr(WINDOW *w, chtype *s, int n)
{
    int k = 0;
    for (int x = w->cx; x < w->lx && (n < 0 || k < n); x++) s[k++] = w->l[w->cy][x];
    s[k] = 0;
    return OK;
}
int winchstr(WINDOW *w, chtype *s) { return winchnstr(w, s, -1); }
int winnstr(WINDOW *w, char *s, int n)
{
    int k = 0;
    for (int x = w->cx; x < w->lx && (n < 0 || k < n); x++) s[k++] = w->l[w->cy][x] & A_CHARTEXT;
    s[k] = 0;
    return k;
}
int winstr(WINDOW *w, char *s) { return winnstr(w, s, -1) < 0 ? ERR : OK; }
static void ouvre_case(WINDOW *w, int x, chtype c)
{
    memmove(w->l[w->cy] + x + 1, w->l[w->cy] + x, (w->lx - x - 1) * sizeof(chtype));
    w->l[w->cy][x] = habille(w, c);
}
int winsch(WINDOW *w, chtype c) { ouvre_case(w, w->cx, c); apres_ecriture(w); return OK; }
int winsnstr(WINDOW *w, const char *s, int n)
{
    for (int x = w->cx; *s && n && x < w->lx; s++, n--) {
        unsigned char c = *s;
        if (c < 32 || c == 127) { ouvre_case(w, x++, '^'); if (x < w->lx) ouvre_case(w, x++, c == 127 ? '?' : c + 64); }
        else ouvre_case(w, x++, c);
    }
    apres_ecriture(w);
    return OK;
}
int winsstr(WINDOW *w, const char *s) { return winsnstr(w, s, -1); }
int wdelch(WINDOW *w) { memmove(w->l[w->cy] + w->cx, w->l[w->cy] + w->cx + 1, (w->lx - w->cx - 1) * sizeof(chtype)); w->l[w->cy][w->lx - 1] = w->fond; apres_ecriture(w); return OK; }
int werase(WINDOW *w) { for (int y = 0; y < w->ly; y++) blancs(w, y, 0, w->lx); w->cy = w->cx = 0; apres_ecriture(w); return OK; }
int wclear(WINDOW *w) { werase(w); w->clear = 1; return OK; }
int wclrtoeol(WINDOW *w) { blancs(w, w->cy, w->cx, w->lx); apres_ecriture(w); return OK; }
int wclrtobot(WINDOW *w) { blancs(w, w->cy, w->cx, w->lx); for (int y = w->cy + 1; y < w->ly; y++) blancs(w, y, 0, w->lx); apres_ecriture(w); return OK; }
int winsdelln(WINDOW *w, int n) { if (n) decale(w, w->cy, w->ly - 1, -n); apres_ecriture(w); return OK; }
int winsertln(WINDOW *w) { return winsdelln(w, 1); }
int wdeleteln(WINDOW *w) { return winsdelln(w, -1); }
int wsetscrreg(WINDOW *w, int h, int b) { if (h < 0 || b >= w->ly || h >= b) return ERR; w->haut = h; w->bas = b; return OK; }
int whline(WINDOW *w, chtype c, int n) { for (int x = w->cx; x < w->lx && n > 0; x++, n--) w->l[w->cy][x] = habille(w, c ? c : ACS_HLINE); apres_ecriture(w); return OK; }
int wvline(WINDOW *w, chtype c, int n) { for (int y = w->cy; y < w->ly && n > 0; y++, n--) w->l[y][w->cx] = habille(w, c ? c : ACS_VLINE); apres_ecriture(w); return OK; }
int wborder(WINDOW *w, chtype g, chtype d, chtype h, chtype b, chtype hg, chtype hd, chtype bg, chtype bd)
{
    int X = w->lx - 1, Y = w->ly - 1;
    for (int x = 1; x < X; x++) w->l[0][x] = habille(w, h ? h : ACS_HLINE), w->l[Y][x] = habille(w, b ? b : ACS_HLINE);
    for (int y = 1; y < Y; y++) w->l[y][0] = habille(w, g ? g : ACS_VLINE), w->l[y][X] = habille(w, d ? d : ACS_VLINE);
    w->l[0][0] = habille(w, hg ? hg : ACS_ULCORNER); w->l[0][X] = habille(w, hd ? hd : ACS_URCORNER);
    w->l[Y][0] = habille(w, bg ? bg : ACS_LLCORNER); w->l[Y][X] = habille(w, bd ? bd : ACS_LRCORNER);
    apres_ecriture(w);
    return OK;
}
int box(WINDOW *w, chtype v, chtype h) { return wborder(w, v, v, h, h, 0, 0, 0, 0); }

/* ---------- attributs ---------- */
int wattron(WINDOW *w, int a) { if (a & A_COLOR) w->attr &= ~A_COLOR; w->attr |= a & A_ATTRIBUTES; return OK; }
int wattroff(WINDOW *w, int a) { if (a & A_COLOR) a |= A_COLOR; w->attr &= ~(a & A_ATTRIBUTES); return OK; }
int wattrset(WINDOW *w, int a) { w->attr = a & A_ATTRIBUTES; return OK; }
int wattr_on(WINDOW *w, attr_t a, void *o) { return wattron(w, a); }
int wattr_off(WINDOW *w, attr_t a, void *o) { return wattroff(w, a); }
int wattr_set(WINDOW *w, attr_t a, short p, void *o) { w->attr = (a & A_ATTRIBUTES & ~A_COLOR) | COLOR_PAIR(p); return OK; }
int wattr_get(WINDOW *w, attr_t *a, short *p, void *o) { if (a) *a = w->attr; if (p) *p = PAIR_NUMBER(w->attr); return OK; }
int wcolor_set(WINDOW *w, short p, void *o) { w->attr = (w->attr & ~A_COLOR) | COLOR_PAIR(p); return OK; }
int wstandout(WINDOW *w) { return wattron(w, A_STANDOUT); }
int wstandend(WINDOW *w) { return wattrset(w, 0); }
int wchgat(WINDOW *w, int n, attr_t a, short p, const void *o)
{
    for (int x = w->cx; x < w->lx && n; x++, n--) w->l[w->cy][x] = (w->l[w->cy][x] & (A_CHARTEXT | A_ALTCHARSET)) | (a & A_ATTRIBUTES & ~A_COLOR) | COLOR_PAIR(p);
    apres_ecriture(w);
    return OK;
}
void wbkgdset(WINDOW *w, chtype c) { w->fond = (c & A_CHARTEXT) ? c : c | ' '; }
int wbkgd(WINDOW *w, chtype c)
{
    chtype avant = w->fond;
    wbkgdset(w, c);
    for (int y = 0; y < w->ly; y++) for (int x = 0; x < w->lx; x++)
        w->l[y][x] = w->l[y][x] == avant ? w->fond : (w->l[y][x] & ~(avant & A_ATTRIBUTES)) | (w->fond & A_ATTRIBUTES);
    apres_ecriture(w);
    return OK;
}
chtype getbkgd(WINDOW *w) { return w->fond; }

/* ---------- recopies ---------- */
int copywin(const WINDOW *s, WINDOW *d, int sy, int sx, int dy, int dx, int dy2, int dx2, int transparent)
{
    if (sy < 0 || sx < 0 || dy < 0 || dx < 0 || dy2 >= d->ly || dx2 >= d->lx || dy2 < dy || dx2 < dx
        || sy + dy2 - dy >= s->ly || sx + dx2 - dx >= s->lx) return ERR;
    for (int y = 0; y <= dy2 - dy; y++)
        for (int x = 0; x <= dx2 - dx; x++) {
            chtype c = s->l[sy + y][sx + x];
            if (!transparent || (c & A_CHARTEXT) != ' ') d->l[dy + y][dx + x] = c;
        }
    apres_ecriture(d);
    return OK;
}
static int superpose(const WINDOW *s, WINDOW *d, int transparent)
{
    int y1 = s->by > d->by ? s->by : d->by, x1 = s->bx > d->bx ? s->bx : d->bx;
    int y2 = (s->by + s->ly < d->by + d->ly ? s->by + s->ly : d->by + d->ly) - 1;
    int x2 = (s->bx + s->lx < d->bx + d->lx ? s->bx + s->lx : d->bx + d->lx) - 1;
    if (y2 < y1 || x2 < x1) return ERR;
    return copywin(s, d, y1 - s->by, x1 - s->bx, y1 - d->by, x1 - d->bx, y2 - d->by, x2 - d->bx, transparent);
}
int overlay(const WINDOW *s, WINDOW *d) { return superpose(s, d, 1); }
int overwrite(const WINDOW *s, WINDOW *d) { return superpose(s, d, 0); }

/* ---------- fenetres dans des fichiers : format propre a ce systeme ---------- */
int putwin(WINDOW *w, FILE *f)
{
    int t[10] = { w->ly, w->lx, w->by, w->bx, w->cy, w->cx, (int)w->attr, (int)w->fond, w->scroll, w->keypad };
    if (fwrite("NCW1", 1, 4, f) != 4 || fwrite(t, sizeof *t, 10, f) != 10) return ERR;
    for (int y = 0; y < w->ly; y++) if (fwrite(w->l[y], sizeof(chtype), w->lx, f) != (size_t)w->lx) return ERR;
    return OK;
}
WINDOW *getwin(FILE *f)
{
    char m[4]; int t[10];
    if (fread(m, 1, 4, f) != 4 || memcmp(m, "NCW1", 4) || fread(t, sizeof *t, 10, f) != 10 || t[0] <= 0 || t[1] <= 0 || t[0] > 2000 || t[1] > 2000) return NULL;
    WINDOW *w = cree_pleine(t[0], t[1], t[2], t[3]);
    if (!w) return NULL;
    w->cy = t[4]; w->cx = t[5]; w->attr = t[6]; w->fond = t[7]; w->scroll = t[8]; w->keypad = t[9];
    for (int y = 0; y < w->ly; y++) if (fread(w->l[y], sizeof(chtype), w->lx, f) != (size_t)w->lx) { delwin(w); return NULL; }
    return w;
}
static int vers_fichier(const char *nom, WINDOW *w)
{
    FILE *f = fopen(nom, "w");
    if (!f) return ERR;
    int r = putwin(w, f);
    return fclose(f) ? ERR : r;
}
int scr_dump(const char *nom) { return E->voulu ? vers_fichier(nom, E->cour) : ERR; }
static WINDOW *depuis_fichier(const char *nom)
{
    FILE *f = fopen(nom, "r");
    if (!f) return NULL;
    WINDOW *w = getwin(f);
    fclose(f);
    return w;
}
static int reprend(const char *nom, int dans_voulu, int dans_cour)
{
    WINDOW *w = depuis_fichier(nom);
    if (!w || !E->voulu) return ERR;
    for (int y = 0; y < w->ly && y < E->lignes; y++) for (int x = 0; x < w->lx && x < E->colonnes; x++) {
        if (dans_voulu) E->voulu->l[y][x] = w->l[y][x];
        if (dans_cour) E->cour->l[y][x] = w->l[y][x];
    }
    delwin(w);
    return OK;
}
int scr_restore(const char *nom) { return reprend(nom, 1, 0); }
int scr_init(const char *nom) { return reprend(nom, 0, 1); }
int scr_set(const char *nom) { return reprend(nom, 1, 1); }

/* ---------- ouverture et fermeture ---------- */
void filter(void) { filtre_une_ligne = 1; }
void use_env(bool v) { __ti_environnement = v; }
int ripoffline(int l, int (*f)(WINDOW *, int))
{
    if (nretirees == 5 || !l) return ERR;
    retirees[nretirees].ligne = l; retirees[nretirees++].f = f;
    return OK;
}
static void slk_peint(void)
{
    WINDOW *w = E->slk_fen;
    if (!w) return;
    static const int groupes[2][3] = { { 3, 5, 8 }, { 4, 8, 8 } };      /* apres quelles etiquettes elargir */
    int n = 8, larg = (w->lx - 9) / 8;
    if (larg > 8) larg = 8;
    if (larg < 1) return;
    int libre = w->lx - n * larg - (n - 1), x = 0;
    for (int i = 0; i < n; i++) {
        int k = strlen(slk_texte[i]);
        if (k > larg) k = larg;
        int av = slk_cadrage[i] == 1 ? (larg - k) / 2 : slk_cadrage[i] == 2 ? larg - k : 0;
        for (int j = 0; j < larg; j++) w->l[0][x + j] = (j >= av && j < av + k ? (unsigned char)slk_texte[i][j - av] : ' ') | slk_a;
        x += larg;
        w->l[0][x < w->lx ? x : w->lx - 1] = ' ';
        x++;
        int fmt = slk_format < 2 ? slk_format : 0;
        if (i + 1 == groupes[fmt][0] || i + 1 == groupes[fmt][1]) x += libre / 2;
    }
}
static int prepare(const char *type, FILE *sor, FILE *ent)
{
    int err;
    E->e = ent ? fileno(ent) : 0; E->s = sor ? fileno(sor) : 1;
    if (setupterm((char *)type, E->s, &err) != OK) return ERR;
    E->term = cur_term;
    if (!cap("cup")) return ERR;
    E->lignes = tigetnum("lines"); E->colonnes = tigetnum("cols");
    if (E->lignes <= 0) E->lignes = 24;
    if (E->colonnes <= 0) E->colonnes = 80;
    if (filtre_une_ligne) E->lignes = 1;
    def_shell_mode();
    E->du_prog = E->du_shell; E->garde = E->du_shell;
    E->du_prog.c_lflag &= ~(ECHO | ECHONL);             /* curses fait lui-meme l'echo */
    E->voulu = cree_pleine(E->lignes, E->colonnes, 0, 0); E->cour = cree_pleine(E->lignes, E->colonnes, 0, 0);
    if (!E->voulu || !E->cour) return ERR;
    int bas = E->lignes, haut = 0;
    E->marge = 0; E->slk_fen = NULL; E->fini = 1;
    if (slk_format >= 0 && bas > 1) {
        E->slk_fen = cree_pleine(1, E->colonnes, --bas, 0);
        E->slk_fen->hors_marge = 1;
    }
    for (int i = 0; i < nretirees && bas - haut > 1; i++) {
        WINDOW *w = cree_pleine(1, E->colonnes, retirees[i].ligne > 0 ? haut++ : --bas, 0);
        w->hors_marge = 1;
        if (retirees[i].f) retirees[i].f(w, E->colonnes);
    }
    E->marge = haut;
    LINES = bas - haut; COLS = E->colonnes;
    E->std = stdscr = cree_pleine(LINES, COLS, 0, 0);
    curscr = E->cour;
    if (!stdscr) return ERR;
    debut_plein_ecran();
    slk_peint();
    if (E->slk_fen) wnoutrefresh(E->slk_fen), E->voulu->cy = E->voulu->cx = 0;
    vide_sortie();
    return OK;
}
WINDOW *initscr(void)
{
    const char *t = getenv("TERM");
    E = &unique;
    if (prepare(NULL, NULL, NULL) != OK) { dprintf(2, "curses : terminal %s inconnu ou incapable de placer le curseur\n", t ? t : "?"); exit(1); }
    return stdscr;
}
static void retient(void) { E->couleurs = COLORS; E->npaires = COLOR_PAIRS; if (E->std) E->std = stdscr; }
SCREEN *newterm(const char *type, FILE *sor, FILE *ent)
{
    struct ecran *avant = E, *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    retient();
    n->visible = 1; n->pos_y = -1; n->echo_mode = 1; n->fini = 1;
    E = n; COLORS = COLOR_PAIRS = 0;
    if (prepare(type, sor, ent) != OK) { E = avant; free(n); set_term(avant); return NULL; }
    return n;
}
SCREEN *set_term(SCREEN *n)
{
    struct ecran *avant = E;
    if (!n) return avant;
    vide_sortie(); retient();
    E = n;
    stdscr = E->std; curscr = E->cour; COLORS = E->couleurs; COLOR_PAIRS = E->npaires;
    if (E->term) { set_curterm(E->term); LINES = E->std->ly; COLS = E->colonnes; }
    return avant;
}
void delscreen(SCREEN *s)
{
    if (!s) return;
    if (s->std) delwin(s->std);
    if (s->voulu) delwin(s->voulu);
    if (s->cour) delwin(s->cour);
    if (s == E) stdscr = curscr = NULL;
    if (s != &unique) { if (s == E) E = &unique; free(s); }
    else s->std = s->voulu = s->cour = NULL;
}
int endwin(void)
{
    if (E->fini) return ERR;
    attributs(0); place(E->lignes - 1, 0); envoie("cnorm"); envoie("rmcup");
    if (!cap("rmcup")) envoie("el");
    vide_sortie();
    tcsetattr(E->e, TCSADRAIN, &E->du_shell);
    E->fini = 1; E->pos_y = -1;
    return OK;
}
bool isendwin(void) { return E->fini && E->voulu != NULL; }

/* ---------- saisie ---------- */
int cbreak(void) { E->du_prog.c_lflag &= ~ICANON; E->du_prog.c_lflag |= ISIG; E->du_prog.c_cc[VMIN] = 1; E->du_prog.c_cc[VTIME] = 0; E->demi = 0; mode(); return OK; }
int nocbreak(void) { E->du_prog.c_lflag |= ICANON; E->demi = 0; mode(); return OK; }
int raw(void) { cbreak(); E->du_prog.c_lflag &= ~ISIG; E->du_prog.c_iflag &= ~IXON; mode(); return OK; }
int noraw(void) { E->du_prog.c_lflag |= ISIG | ICANON; E->du_prog.c_iflag |= E->du_shell.c_iflag & IXON; mode(); return OK; }
int halfdelay(int d) { if (d < 1 || d > 255) return ERR; cbreak(); E->demi = d * 100; return OK; }
int echo(void) { E->echo_mode = 1; return OK; }
int noecho(void) { E->echo_mode = 0; return OK; }
int nl(void) { E->du_prog.c_iflag |= ICRNL; mode(); return OK; }
int nonl(void) { E->du_prog.c_iflag &= ~ICRNL; mode(); return OK; }
void qiflush(void) { E->du_prog.c_lflag &= ~NOFLSH; mode(); }
void noqiflush(void) { E->du_prog.c_lflag |= NOFLSH; mode(); }
int intrflush(WINDOW *w, bool v) { if (v) qiflush(); else noqiflush(); return OK; }
int meta(WINDOW *w, bool v) { if (v) E->du_prog.c_iflag &= ~ISTRIP; else E->du_prog.c_iflag |= ISTRIP; mode(); return OK; }
int typeahead(int fd) { return OK; }                 /* la frappe d'avance n'interrompt pas l'affichage */
int keypad(WINDOW *w, bool v) { w->keypad = v; return OK; }
void wtimeout(WINDOW *w, int ms) { w->delai = ms < 0 ? -1 : ms; }
int nodelay(WINDOW *w, bool v) { w->delai = v ? 0 : -1; return OK; }
int notimeout(WINDOW *w, bool v) { w->notimeout = v; return OK; }
/* un octet, en attendant au plus ms millisecondes (-1 : sans limite) */
static int octet(int ms)
{
    if (ms >= 0) {
        struct pollfd p = { E->e, POLLIN, 0 };
        if (poll(&p, 1, ms) <= 0) return ERR;
    }
    unsigned char c;
    return read(E->e, &c, 1) == 1 ? c : ERR;
}
#include "curses_touches.h"
int ungetch(int c) { if (E->n_attente >= 64) return ERR; E->attente[E->n_attente++] = c; return OK; }
int has_key(int code) { for (unsigned i = 0; i < sizeof touches / sizeof *touches; i++) if (touches[i].code == code) return cap(touches[i].nom) != NULL; return 0; }
int wgetch(WINDOW *w)
{
    if (!E->fini && !w->tampon && (w->marque == NULL || is_wintouched(w))) wrefresh(w);
    else if (!E->fini && !w->tampon && E->voulu) { E->voulu->cy = E->marge + w->by + w->cy; E->voulu->cx = w->bx + w->cx; doupdate(); }
    if (E->n_attente) return E->attente[--E->n_attente];
    int c = octet(w->delai >= 0 ? w->delai : E->demi ? E->demi : -1);
    if (c == ERR) return ERR;
    if (c == 27 && w->keypad) {
        char s[12] = "\033"; int n = 1, d;
        while (n < 11 && (d = octet(w->notimeout ? -1 : 100)) != ERR) {
            s[n++] = d; s[n] = 0;
            int possible = 0;
            for (unsigned i = 0; i < sizeof touches / sizeof *touches; i++) {
                const char *k = cap(touches[i].nom);
                if (!k) continue;
                if (!strcmp(k, s)) return touches[i].code;
                possible |= !strncmp(k, s, n);
            }
            if (!possible) break;
        }
        while (n > 1) ungetch((unsigned char)s[--n]);
    }
    if (w->keypad && (c == 127 || c == 8)) c = KEY_BACKSPACE;
    if (E->echo_mode && c < 256 && (E->du_prog.c_lflag & ICANON) == 0) { waddch(w, c); wrefresh(w); }
    return c;
}
int wgetnstr(WINDOW *w, char *s, int max)
{
    int n = 0, e = E->echo_mode, k = w->keypad;
    E->echo_mode = 0; w->keypad = 1;
    struct termios avant = E->du_prog;
    E->du_prog.c_lflag &= ~ICANON; E->du_prog.c_cc[VMIN] = 1; E->du_prog.c_cc[VTIME] = 0; mode();
    int c, efface = E->du_shell.c_cc[VERASE], tue = E->du_shell.c_cc[VKILL];
    while ((c = wgetch(w)) != ERR && c != '\n' && c != '\r' && c != KEY_ENTER) {
        if (c == KEY_BACKSPACE || c == efface || c == KEY_LEFT) { if (n) { n--; if (e && w->cx) w->cx--, wdelch(w); } }
        else if (c == tue) { while (n) { n--; if (e && w->cx) w->cx--, wdelch(w); } }
        else if (c < 256 && (max < 0 || n < max)) { s[n++] = c; if (e) waddch(w, c); }
    }
    s[n] = 0;
    E->du_prog = avant; mode(); E->echo_mode = e; w->keypad = k;
    return c == ERR ? ERR : OK;
}
int wgetstr(WINDOW *w, char *s) { return wgetnstr(w, s, -1); }
int flushinp(void) { E->n_attente = 0; tcflush(E->e, TCIFLUSH); return OK; }

/* ---------- formats ---------- */
int vw_printw(WINDOW *w, const char *f, va_list ap) { char b[2048]; vsnprintf(b, sizeof b, f, ap); return waddstr(w, b); }
#define AVEC(appel) va_list ap; va_start(ap, f); int r = appel(w_, f, ap); va_end(ap); return r
int printw(const char *f, ...) { WINDOW *w_ = stdscr; AVEC(vw_printw); }
int wprintw(WINDOW *w_, const char *f, ...) { AVEC(vw_printw); }
int mvprintw(int y, int x, const char *f, ...) { WINDOW *w_ = stdscr; if (wmove(w_, y, x)) return ERR; AVEC(vw_printw); }
int mvwprintw(WINDOW *w_, int y, int x, const char *f, ...) { if (wmove(w_, y, x)) return ERR; AVEC(vw_printw); }
int vw_scanw(WINDOW *w, const char *f, va_list ap) { char b[1024]; if (wgetnstr(w, b, sizeof b - 1) == ERR) return ERR; return vsscanf(b, f, ap); }
int scanw(const char *f, ...) { WINDOW *w_ = stdscr; AVEC(vw_scanw); }
int wscanw(WINDOW *w_, const char *f, ...) { AVEC(vw_scanw); }
int mvscanw(int y, int x, const char *f, ...) { WINDOW *w_ = stdscr; if (wmove(w_, y, x)) return ERR; AVEC(vw_scanw); }
int mvwscanw(WINDOW *w_, int y, int x, const char *f, ...) { if (wmove(w_, y, x)) return ERR; AVEC(vw_scanw); }

/* ---------- divers ---------- */
int curs_set(int v)
{
    int a = E->visible;
    if (v < 0 || v > 2) return ERR;
    const char *n = !v ? "civis" : v == 2 && cap("cvvis") ? "cvvis" : "cnorm";
    if (!cap(n)) return ERR;
    E->visible = v; envoie(n); vide_sortie();
    return a;
}
int beep(void) { envoie(cap("bel") ? "bel" : "flash"); vide_sortie(); return OK; }
int flash(void) { envoie(cap("flash") ? "flash" : "bel"); vide_sortie(); return OK; }
int napms(int ms) { struct timespec t = { ms / 1000, (ms % 1000) * 1000000L }; if (ms > 0) nanosleep(&t, NULL); return OK; }
int delay_output(int ms) { vide_sortie(); return napms(ms); }
int mvcur(int oy, int ox, int ny, int nx)
{
    if (ny < 0 || nx < 0 || !cap("cup")) return ERR;
    envoie2("cup", ny, nx); vide_sortie(); E->pos_y = -1;
    return OK;
}
int baudrate(void) { return (int)cfgetospeed(&E->du_shell); }
char erasechar(void) { return E->du_shell.c_cc[VERASE]; }
char killchar(void) { return E->du_shell.c_cc[VKILL]; }
int has_ic(void) { return cap("ich1") || cap("ich") || cap("smir"); }
int has_il(void) { return (cap("il1") || cap("il")) && (cap("dl1") || cap("dl")); }
char *longname(void)
{
    static char b[128];
    const char *p = cur_term ? strrchr(cur_term->noms, '|') : NULL;
    snprintf(b, sizeof b, "%s", p ? p + 1 : cur_term ? cur_term->noms : "");
    return b;
}
char *termname(void)
{
    static char b[15];
    const char *t = getenv("TERM");
    snprintf(b, sizeof b, "%s", t && *t ? t : "noyau");
    return b;
}
char *unctrl(chtype c)
{
    static char b[8];
    int x = c & A_CHARTEXT, n = 0;
    if (x >= 128) b[n++] = 'M', b[n++] = '-', x -= 128;
    if (x < 32 || x == 127) b[n++] = '^', b[n++] = x == 127 ? '?' : x + 64;
    else b[n++] = x;
    b[n] = 0;
    return b;
}
char *keyname(int c)
{
    if (c >= KEY_F0 && c < KEY_F0 + 64) { static char f[16]; snprintf(f, sizeof f, "KEY_F(%d)", c - KEY_F0); return f; }
    for (unsigned i = 0; i < sizeof noms_touches / sizeof *noms_touches; i++) if (noms_touches[i].code == c) return (char *)noms_touches[i].nom;
    return c >= 0 && c < 256 ? unctrl(c) : NULL;
}
chtype termattrs(void)
{
    static const struct { const char *c; chtype a; } t[] = { { "bold", A_BOLD }, { "dim", A_DIM }, { "blink", A_BLINK }, { "invis", A_INVIS }, { "prot", A_PROTECT },
        { "smul", A_UNDERLINE }, { "rev", A_REVERSE }, { "smso", A_STANDOUT }, { "smacs", A_ALTCHARSET } };
    chtype r = 0;
    for (int i = 0; i < 9; i++) if (cap(t[i].c)) r |= t[i].a;
    return r;
}
static void colle(attr_t a, short p, int (*f)(int))
{
    int c = E->couleurs;
    ecrivain = f;
    if (!(a & A_ALTCHARSET)) ecrit_cap("rmacs", -1);
    pose_attributs((a & A_ATTRIBUTES & ~A_COLOR) | COLOR_PAIR(p));
    E->couleurs = c;
}
static int sur_la_sortie(int c) { char x = c; return write(cur_term ? cur_term->fd : 1, &x, 1) == 1 ? c : -1; }
int vidputs(chtype a, int (*f)(int)) { colle(a, PAIR_NUMBER(a), f); return OK; }
int vidattr(chtype a) { fflush(stdout); return vidputs(a, sur_la_sortie); }
int vid_puts(attr_t a, short p, void *o, int (*f)(int)) { colle(a, p, f); return OK; }
int vid_attr(attr_t a, short p, void *o) { fflush(stdout); return vid_puts(a, p, o, sur_la_sortie); }

/* ---------- couleurs ---------- */
int has_colors(void) { return tigetnum("colors") > 0 && (cap("setaf") || cap("setf")); }
int start_color(void)
{
    if (!has_colors()) return ERR;
    COLORS = tigetnum("colors"); COLOR_PAIRS = 64; E->couleurs = COLORS; E->npaires = 64; E->paires[0][0] = COLOR_WHITE;
    return OK;
}
int init_pair(short p, short e, short f)
{
    if (p < 1 || p >= 64 || e < 0 || e > 7 || f < 0 || f > 7) return ERR;
    E->paires[p][0] = e; E->paires[p][1] = f;
    if (E->cour) E->cour->clear = 1;
    return OK;
}
int pair_content(short p, short *e, short *f) { if (p < 0 || p >= 64 || !E->couleurs) return ERR; *e = E->paires[p][0]; *f = E->paires[p][1]; return OK; }
int can_change_color(void) { return tigetflag("ccc") == 1 && cap("initc"); }
static short teintes[8][3] = { { 0, 0, 0 }, { 680, 0, 0 }, { 0, 680, 0 }, { 680, 680, 0 }, { 0, 0, 680 }, { 680, 0, 680 }, { 0, 680, 680 }, { 680, 680, 680 } };
int color_content(short c, short *r, short *v, short *b) { if (c < 0 || c > 7 || !E->couleurs) return ERR; *r = teintes[c][0]; *v = teintes[c][1]; *b = teintes[c][2]; return OK; }
int init_color(short c, short r, short v, short b)
{
    if (!can_change_color() || c < 0 || c > 7 || r < 0 || r > 1000 || v < 0 || v > 1000 || b < 0 || b > 1000) return ERR;
    teintes[c][0] = r; teintes[c][1] = v; teintes[c][2] = b;
    const char *s = cap("initc");
    tputs(tparm(s, (long)c, (long)r, (long)v, (long)b, 0L, 0L, 0L, 0L, 0L), 1, emet); vide_sortie();
    return OK;
}

/* ---------- etiquettes de touches : sur la derniere ligne ---------- */
int slk_init(int format) { if (format < 0 || format > 1) return ERR; slk_format = format; return OK; }
int slk_set(int n, const char *t, int cadrage)
{
    if (n < 1 || n > 8 || cadrage < 0 || cadrage > 2) return ERR;
    if (!t) t = "";
    while (*t == ' ') t++;
    snprintf(slk_texte[n - 1], sizeof slk_texte[0], "%s", t);
    slk_cadrage[n - 1] = cadrage;
    slk_peint();
    return OK;
}
char *slk_label(int n) { static char b[9]; if (n < 1 || n > 8) return NULL; snprintf(b, sizeof b, "%s", slk_texte[n - 1]); return b; }
int slk_noutrefresh(void) { if (!E->slk_fen) return ERR; int y = E->voulu->cy, x = E->voulu->cx; wnoutrefresh(E->slk_fen); E->voulu->cy = y; E->voulu->cx = x; return OK; }
int slk_refresh(void) { return slk_noutrefresh() == ERR ? ERR : doupdate(); }
int slk_clear(void) { if (!E->slk_fen) return ERR; werase(E->slk_fen); return slk_refresh(); }
int slk_restore(void) { if (!E->slk_fen) return ERR; slk_peint(); return slk_refresh(); }
int slk_touch(void) { return E->slk_fen ? touchwin(E->slk_fen) : ERR; }
int slk_attrset(chtype a) { slk_a = a & A_ATTRIBUTES; slk_peint(); return OK; }
int slk_attron(chtype a) { return slk_attrset(slk_a | a); }
int slk_attroff(chtype a) { return slk_attrset(slk_a & ~a); }
int slk_attr_on(attr_t a, void *o) { return slk_attron(a); }
int slk_attr_off(attr_t a, void *o) { return slk_attroff(a); }
int slk_attr_set(attr_t a, short p, void *o) { return slk_attrset((a & ~A_COLOR) | COLOR_PAIR(p)); }
int slk_color(short p) { return slk_attrset((slk_a & ~A_COLOR) | COLOR_PAIR(p)); }
int slk_attr(void) { return slk_a; }

/* ---------- formes derivees : sur stdscr et avec deplacement ---------- */
#include "curses_formes.h"
