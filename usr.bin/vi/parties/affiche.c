typedef struct { char *s; unsigned marques; char choisie; } Ligne;
static Ligne *T;
static int nb, cap;                         /* nombre de lignes et place reservee */
static int lig, col, voulue;                /* curseur (ligne et octet, comptes a partir de 0), colonne visee */
static int marque_col[26];                  /* colonne des marques, pour ` */
static int prec_l = -1, prec_c;             /* position avant le dernier saut, pour '' et `` */
static char *ligne_u; static int lig_u = -1;        /* la ligne telle qu'elle etait, pour "U" */
static int point[4096], npoint;             /* les touches de la derniere modification, pour "." */
static int haut, saut;                      /* premiere ligne affichee et rangees deja passees de celle-ci */
static char fichier[PATH_MAX], autre[PATH_MAX], message[512];
static int modifie, lecture_seule, ex_mode, silencieux, visuel, termine, code_sortie, erreur_cmd;
static char **liste; static int nliste, iliste;
static int o_ai, o_ic, o_list, o_nu, o_smd = 1, o_ws = 1, o_sw = 8, o_ts = 8;
static struct { char *t; int lignes; } reg[64];     /* 0 sans nom, 1-9 retraits, 10-35 lettres */
static sigjmp_buf retour;
static volatile sig_atomic_t interrompu;

static void *alloue(void *p, size_t n) { p = realloc(p, n ? n : 1); if (!p) { if (visuel) endwin(); dprintf(2, "vi: plus de memoire\n"); exit(2); } return p; }
static char *copie(const char *s, int n) { char *r = alloue(NULL, n + 1); memcpy(r, s, n); r[n] = 0; return r; }
static void dit(const char *f, ...) { va_list ap; va_start(ap, f); vsnprintf(message, sizeof message, f, ap); va_end(ap); if (ex_mode && !silencieux) { printf("%s\n", message); fflush(stdout); message[0] = 0; } }
static void refus(const char *m) { erreur_cmd = 1; dit("%s", m); }

/* ---------- tampon ---------- */
static void insere_ligne(int a, const char *s, int n)
{
    if (nb == cap) T = alloue(T, (cap = cap ? cap * 2 : 256) * sizeof *T);
    memmove(T + a + 1, T + a, (nb - a) * sizeof *T);
    T[a].s = copie(s, n); T[a].marques = 0; T[a].choisie = 0; nb++;
}
static void retire_lignes(int a, int n)
{
    for (int i = a; i < a + n; i++) free(T[i].s);
    memmove(T + a, T + a + n, (nb - a - n) * sizeof *T);
    nb -= n;
}
static void remplace(int i, const char *s, int n) { char *r = copie(s, n); free(T[i].s); T[i].s = r; }
static int lon(int i) { return i >= 0 && i < nb ? (int)strlen(T[i].s) : 0; }
/* le texte des lignes a..b, chacune suivie d'un saut de ligne */
static char *texte_lignes(int a, int b)
{
    size_t n = 0;
    for (int i = a; i <= b && i < nb; i++) n += strlen(T[i].s) + 1;
    char *r = alloue(NULL, n + 1), *p = r;
    for (int i = a; i <= b && i < nb; i++) { size_t l = strlen(T[i].s); memcpy(p, T[i].s, l); p += l; *p++ = '\n'; }
    *p = 0;
    return r;
}
/* insere un texte avant la colonne c de la ligne l ; *fl *fc recoivent la position qui suit */
static void insere_texte(int l, int c, const char *t, int *fl, int *fc)
{
    if (!nb) insere_ligne(0, "", 0);
    char *queue = copie(T[l].s + c, lon(l) - c);
    const char *nlc = strchr(t, '\n');
    int premier = nlc ? (int)(nlc - t) : (int)strlen(t);
    char *s = alloue(NULL, c + premier + strlen(queue) + 1);
    memcpy(s, T[l].s, c); memcpy(s + c, t, premier); s[c + premier] = 0;
    free(T[l].s); T[l].s = s;
    int pos = c + premier;
    while (nlc) {
        t = nlc + 1; nlc = strchr(t, '\n');
        pos = nlc ? (int)(nlc - t) : (int)strlen(t);
        insere_ligne(++l, t, pos);
    }
    size_t n = strlen(T[l].s);
    T[l].s = alloue(T[l].s, n + strlen(queue) + 1); strcpy(T[l].s + n, queue);
    free(queue);
    if (fl) *fl = l;
    if (fc) *fc = pos;
}
static char *extrait(int l1, int c1, int l2, int c2)        /* de (l1,c1) a (l2,c2) exclu */
{
    size_t n = 0;
    for (int i = l1; i <= l2; i++) n += lon(i) + 1;
    char *r = alloue(NULL, n + 1), *p = r;
    for (int i = l1; i <= l2; i++) {
        int a = i == l1 ? c1 : 0, b = i == l2 ? c2 : lon(i);
        if (b > a) memcpy(p, T[i].s + a, b - a), p += b - a;
        if (i < l2) *p++ = '\n';
    }
    *p = 0;
    return r;
}
static void supprime(int l1, int c1, int l2, int c2)
{
    char *s = alloue(NULL, c1 + (lon(l2) - c2) + 1);
    memcpy(s, T[l1].s, c1); strcpy(s + c1, T[l2].s + c2);
    free(T[l1].s); T[l1].s = s;
    if (l2 > l1) retire_lignes(l1 + 1, l2 - l1);
}
static void range(int r, char *t, int lignes)
{
    int cible = 0, ajout = 0;
    if (r >= 'a' && r <= 'z') cible = 10 + r - 'a';
    else if (r >= 'A' && r <= 'Z') cible = 10 + r - 'A', ajout = 1;
    else if (r >= '1' && r <= '9') cible = r - '0';
    if (ajout && reg[cible].t) {
        char *s = alloue(NULL, strlen(reg[cible].t) + strlen(t) + 1);
        strcpy(s, reg[cible].t); strcat(s, t); free(t); t = s; lignes |= reg[cible].lignes;
    }
    free(reg[cible].t); reg[cible].t = t; reg[cible].lignes = lignes;
    if (cible) { free(reg[0].t); reg[0].t = copie(t, strlen(t)); reg[0].lignes = lignes; }
}
/* un retrait de lignes entieres pousse les registres numerotes */
static void range_retrait(int r, char *t, int lignes)
{
    if (!r && (lignes || strchr(t, '\n'))) {
        free(reg[9].t);
        for (int i = 9; i > 1; i--) reg[i] = reg[i - 1];
        reg[1].t = copie(t, strlen(t)); reg[1].lignes = lignes;
    }
    range(r, t, lignes);
}
static int numero_reg(int r) { return r >= 'a' && r <= 'z' ? 10 + r - 'a' : r >= 'A' && r <= 'Z' ? 10 + r - 'A' : r >= '1' && r <= '9' ? r - '0' : 0; }

/* ---------- annulation : un seul niveau, "u" le defait puis le refait ---------- */
static char *avant_texte; static int avant_lig, avant_col, avant_vide, photo_prise;
static void photo(void)
{
    if (lig != lig_u && lig < nb) { free(ligne_u); ligne_u = copie(T[lig].s, strlen(T[lig].s)); lig_u = lig; }
    if (photo_prise) return;
    photo_prise = 1;
    free(avant_texte); avant_texte = texte_lignes(0, nb - 1); avant_lig = lig; avant_col = col; avant_vide = !nb;
    modifie++;
}
static void relit_texte(const char *t)
{
    retire_lignes(0, nb);
    while (*t) { const char *f = strchr(t, '\n'); int n = f ? (int)(f - t) : (int)strlen(t); insere_ligne(nb, t, n); t += n + (f != 0); }
}
static void annule(void)
{
    if (!avant_texte) { refus("rien a annuler"); return; }
    char *t = texte_lignes(0, nb - 1);
    int l = lig, c = col;
    relit_texte(avant_texte);
    lig = avant_lig; col = avant_col;
    free(avant_texte); avant_texte = t; avant_lig = l; avant_col = c;
    modifie++;
}

/* ---------- fichiers ---------- */
static long lit_fichier(const char *nom, int apres)      /* insere apres la ligne "apres" (0 : au debut) ; rend le nombre d'octets */
{
    int f = open(nom, O_RDONLY);
    if (f < 0) return -1;
    char b[4096], *l = NULL; size_t n = 0, c = 0; ssize_t r; long total = 0;
    while ((r = read(f, b, sizeof b)) > 0) {
        total += r;
        for (int i = 0; i < r; i++) {
            if (b[i] == '\n') { insere_ligne(apres++, l ? l : "", n); n = 0; continue; }
            if (!b[i]) continue;
            if (n + 1 >= c) l = alloue(l, c = c ? c * 2 : 256);
            l[n++] = b[i];
        }
    }
    if (n) insere_ligne(apres, l, n);
    free(l); close(f);
    return r < 0 ? -1 : total;
}
static int ecrit_fd(int f, int a, int b)
{
    char *t = nb ? texte_lignes(a, b) : copie("", 0);
    size_t n = strlen(t), fait = 0;
    while (fait < n) { ssize_t r = write(f, t + fait, n - fait); if (r <= 0) break; fait += r; }
    free(t);
    return fait < n ? -1 : (int)n;
}
static int ecrit_fichier(const char *nom, int a, int b, int ajout, int force)
{
    struct stat s;
    if (!*nom) { refus("pas de nom de fichier"); return -1; }
    if (lecture_seule && !force) { refus("fichier en lecture seule (ajouter ! pour forcer)"); return -1; }
    if (!force && !ajout && strcmp(nom, fichier) && !stat(nom, &s) && S_ISREG(s.st_mode)) { refus("le fichier existe (ajouter ! pour l'ecraser)"); return -1; }
    int f = open(nom, O_WRONLY | O_CREAT | (ajout ? O_APPEND : O_TRUNC), 0666);
    int n = f < 0 ? -1 : ecrit_fd(f, a, b);
    if (f >= 0 && close(f)) n = -1;
    if (n < 0) { erreur_cmd = 1; dit("%s: %s", nom, strerror(errno)); return -1; }
    dit("\"%s\" %d lignes, %d caracteres", nom, nb ? b - a + 1 : 0, n);
    if (!a && b >= nb - 1) modifie = 0;
    return 0;
}
static void ouvre(const char *nom)
{
    retire_lignes(0, nb);
    free(avant_texte); avant_texte = NULL;
    lig_u = prec_l = -1;
    if (nom != fichier) { if (fichier[0]) strcpy(autre, fichier); snprintf(fichier, sizeof fichier, "%s", nom); }
    lig = col = haut = saut = voulue = 0; modifie = 0;
    if (!*fichier) return;
    long n = lit_fichier(fichier, 0);
    if (n < 0) dit("\"%s\" [nouveau fichier]", fichier);
    else dit("\"%s\" %d lignes, %ld caracteres%s", fichier, nb, n, access(fichier, W_OK) ? " [lecture seule]" : "");
}

/* ---------- affichage ---------- */
static int largeur_de(int c, int x) { return c == '\t' && !o_list ? o_ts - x % o_ts : c < 32 || c == 127 ? 2 : 1; }
static int colonne_ecran(int l, int c)
{
    int x = 0;
    for (int i = 0; i < c && i < lon(l); i++) x += largeur_de((unsigned char)T[l].s[i], x);
    return x;
}
static int octet_a_la_colonne(int l, int x)
{
    int i = 0, a = 0, n = lon(l);
    while (i < n) { int w = largeur_de((unsigned char)T[l].s[i], a); if (a + w > x) break; a += w; i++; }
    return i;
}
static int marge(void) { return o_nu ? 8 : 0; }
static int rangees(int l)
{
    int x = marge() + colonne_ecran(l, lon(l)) + o_list;
    return x ? (x + COLS - 1) / COLS : 1;
}
static void cadre(void)
{
    int h = LINES - 1, r = (marge() + colonne_ecran(lig, col)) / COLS;
    if (lig < haut || (lig == haut && r < saut)) { haut = lig; saut = r < h ? 0 : r - h + 1; }
    if (lig != haut) saut = 0;
    for (;;) {
        int y = -saut;
        for (int i = haut; i < lig; i++) { y += rangees(i); if (y >= h) break; }
        if (lig == haut) { if (r - saut >= h) saut = r - h + 1; return; }
        /* la ligne du curseur doit tenir entiere si elle le peut */
        int besoin = rangees(lig) < h ? rangees(lig) : r + 1;
        if (y + besoin <= h) return;
        haut++; saut = 0;
    }
}
static const char *mode_affiche = "";
static void affiche(void)
{
    cadre();
    erase();
    int h = LINES - 1, y = -saut, cy = 0, cx = 0;
    for (int l = haut; y < h; l++) {
        if (l >= nb) { if (y >= 0 && !(l == 0)) mvaddch(y, 0, '~'); y++; continue; }
        int r = rangees(l);
        if (y > 0 && y + r > h && l != lig) { for (; y < h; y++) mvaddch(y, 0, '@'); break; }
        int x = 0, c = 0, n = lon(l);
        #define POSE(ch) do { int p_ = marge() + x++; int yy_ = y + p_ / COLS; if (yy_ >= 0 && yy_ < h) mvaddch(yy_, p_ % COLS, (unsigned char)(ch)); } while (0)
        if (o_nu && y >= 0) { move(y, 0); printw("%6d  ", l + 1); }
        for (; c <= n; c++) {
            if (l == lig && c == col) {
                int p = marge() + x + (c < n && T[l].s[c] == '\t' && !o_list && visuel && !*mode_affiche ? largeur_de('\t', x) - 1 : 0);
                cy = y + p / COLS; cx = p % COLS;
            }
            if (c == n) break;
            unsigned char ch = T[l].s[c];
            if (ch == '\t' && !o_list) for (int k = largeur_de(ch, x); k; k--) POSE(' ');
            else if (ch < 32 || ch == 127) { POSE('^'); POSE(ch == 127 ? '?' : ch + 64); }
            else POSE(ch);
        }
        if (o_list) POSE('$');
        y += r;
        #undef POSE
    }
    move(h, 0);
    if (message[0]) addnstr(message, COLS - 1);
    else if (*mode_affiche && o_smd) { move(h, COLS - 16); addstr(mode_affiche); }
    if (cy >= h) cy = h - 1;
    move(cy < 0 ? 0 : cy, cx);
    refresh();
}
