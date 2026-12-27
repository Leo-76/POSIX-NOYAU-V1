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
