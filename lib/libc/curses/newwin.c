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
