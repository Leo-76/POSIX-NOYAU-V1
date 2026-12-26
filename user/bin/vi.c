/* vi et ex : un editeur ecrit pour ce systeme. Le tampon est un tableau de lignes ; vi s'affiche avec curses.
   "." rejoue les touches de la derniere modification. */
#include <libc.h>
#include <curses.h>
#include <regex.h>
#include <setjmp.h>
#include <fcntl.h>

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

/* ---------- touches ---------- */
static int file_t[4096], nfile_t, tete_t;           /* touches a rejouer */
static int enregistre[4096], nenr, rejoue_prof;
static int fin_entree;
static int touche(void)
{
    int c;
    if (tete_t < nfile_t) c = file_t[tete_t++];
    else {
        tete_t = nfile_t = 0; rejoue_prof = 0;
        do c = getch(); while (c == ERR && errno == EINTR && !interrompu);
        if (c == ERR) {
            if (interrompu) c = 3;
            else if (++fin_entree > 3) { endwin(); exit(modifie ? 1 : 0); }     /* entree fermee */
            else c = 27;
        }
    }
    if (nenr < 4096) enregistre[nenr++] = c;
    return c;
}
static void pousse(const int *t, int n)
{
    if (++rejoue_prof > 100 || n + nfile_t - tete_t > 4096) { nfile_t = tete_t = 0; refus("repetition trop longue"); return; }
    memmove(file_t + n, file_t + tete_t, (nfile_t - tete_t) * sizeof *file_t);
    memcpy(file_t, t, n * sizeof *t);
    nfile_t += n - tete_t; tete_t = 0;
}

/* ---------- ex ---------- */
static char dernier_motif[256], dernier_remplacement[256], dernier_filtre[256];
static void execute_ex(char *);
static int lit_ligne_ex(char *, int, int);
static int compile(regex_t *r, const char *m)
{
    if (*m) snprintf(dernier_motif, sizeof dernier_motif, "%s", m);
    if (!dernier_motif[0]) { refus("pas de motif precedent"); return -1; }
    if (regcomp(r, dernier_motif, o_ic ? REG_ICASE : 0)) { refus("motif incorrect"); return -1; }
    return 0;
}
/* la ligne suivante ou precedente qui contient le motif */
static int cherche_ligne(const char *m, int depuis, int sens)
{
    regex_t r;
    if (compile(&r, m)) return -1;
    int l = depuis, trouve = -1;
    for (int k = 0; k < nb; k++) {
        l += sens;
        if (l >= nb) { if (!o_ws) break; l = 0; }
        if (l < 0) { if (!o_ws) break; l = nb - 1; }
        if (!regexec(&r, T[l].s, 0, NULL, 0)) { trouve = l; break; }
    }
    regfree(&r);
    if (trouve < 0) refus("motif introuvable");
    return trouve;
}
static const char *lit_motif(const char *p, int delim, char *m, int cap_m)
{
    int n = 0;
    while (*p && *p != delim && n < cap_m - 2) {
        if (*p == '\\' && p[1]) { if (p[1] != delim) m[n++] = '\\'; p++; }
        m[n++] = *p++;
    }
    m[n] = 0;
    if (*p == delim) p++;
    return p;
}
/* une adresse : rend 1 et la ligne (a partir de 1) si "p" en commence une */
static int adresse(const char **p, int courante, int *v)
{
    const char *s = *p;
    int a = courante, vu = 1;
    while (*s == ' ') s++;
    if (*s == '.') s++;
    else if (*s == '$') a = nb, s++;
    else if (isdigit(*s)) a = strtol(s, (char **)&s, 10);
    else if (*s == '\'' && islower(s[1])) {
        a = -1;
        for (int i = 0; i < nb; i++) if (T[i].marques & (1u << (s[1] - 'a'))) a = i + 1;
        if (a < 0) { refus("marque absente"); a = courante; }
        s += 2;
    } else if (*s == '/' || *s == '?') {
        char m[256]; int d = *s;
        s = lit_motif(s + 1, d, m, sizeof m);
        int l = cherche_ligne(m, courante - 1, d == '/' ? 1 : -1);
        a = l < 0 ? courante : l + 1;
    } else vu = 0;
    for (;;) {
        while (*s == ' ') s++;
        if (*s != '+' && *s != '-') break;
        int sg = *s++ == '+' ? 1 : -1;
        a += sg * (isdigit(*s) ? (int)strtol(s, (char **)&s, 10) : 1);
        vu = 1;
    }
    *p = s; *v = a;
    return vu;
}
/* lance "cmd" par le shell ; entree et sortie eventuelles dans des fichiers */
static int lance(const char *cmd, const char *entree, const char *sortie)
{
    pid_t p = fork();
    if (!p) {
        signal(SIGINT, SIG_DFL);
        if (entree) { int f = open(entree, O_RDONLY); dup2(f, 0); close(f); }
        if (sortie) { int f = open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0600); dup2(f, 1); dup2(f, 2); close(f); }
        execl("/bin/sh", "sh", "-c", cmd, (char *)0);
        _exit(127);
    }
    int st = -1;
    if (p > 0) while (waitpid(p, &st, 0) < 0 && errno == EINTR) { }
    return p > 0 ? st : -1;
}
/* remplace les lignes a..b par leur passage dans la commande (b < a : insere sa sortie apres a) */
static void filtre(int a, int b, const char *cmd)
{
    char e[] = "/tmp/viXXXXXX", s[] = "/tmp/viXXXXXX";
    int fe = mkstemp(e), fs = mkstemp(s);
    if (fe < 0 || fs < 0) { refus("fichier temporaire impossible"); return; }
    if (b >= a) ecrit_fd(fe, a, b);
    close(fe); close(fs);
    photo();
    lance(cmd, e, s);
    if (b >= a) { retire_lignes(a, b - a + 1); lit_fichier(s, a); lig = a; }
    else { int avant = nb; lit_fichier(s, a + 1 > nb ? nb : a + 1); lig = a + nb - avant; }
    unlink(e); unlink(s);
    if (lig >= nb) lig = nb ? nb - 1 : 0;
    col = 0;
}
static void substitue(int a, int b, const char *p, int encore)
{
    char m[256], r[256];
    if (!encore) {
        int d = *p;
        if (!d || isalnum(d) || d == ' ') encore = 1;
        else {
            p = lit_motif(p + 1, d, m, sizeof m);
            int n = 0;
            while (*p && *p != d && n < 254) { if (*p == '\\' && p[1]) { if (p[1] != d) r[n++] = '\\'; p++; } r[n++] = *p++; }
            r[n] = 0;
            if (*p == d) p++;
            if (strcmp(r, "%")) strcpy(dernier_remplacement, r);
        }
    }
    if (encore) m[0] = 0;
    int global = 0, affiche_apres = 0;
    for (; *p; p++) { if (*p == 'g') global = 1; else if (*p == 'p') affiche_apres = 1; }
    regex_t re;
    if (compile(&re, m)) return;
    int faits = 0;
    for (int l = a; l <= b && l < nb; l++) {
        char *s = copie(T[l].s, lon(l)), *o = NULL; size_t n = 0, c = 0;
        regmatch_t g[10];
        const char *q = s; int change = 0;
        #define SORT(x) do { if (n + 2 > c) o = alloue(o, c = c * 2 + 128); o[n++] = (x); } while (0)
        while (!regexec(&re, q, 10, g, q > s ? REG_NOTBOL : 0)) {
            for (int i = 0; i < g[0].rm_so; i++) SORT(q[i]);
            for (const char *t = dernier_remplacement; *t; t++) {
                int k = -1;
                if (*t == '&') k = 0;
                else if (*t == '\\' && t[1] >= '1' && t[1] <= '9') k = *++t - '0';
                else if (*t == '\\' && t[1]) { t++; SORT(*t == 'n' || *t == 'r' ? '\n' : *t); continue; }
                if (k < 0) { SORT(*t == '\r' ? '\n' : *t); continue; }
                for (long i = g[k].rm_so; g[k].rm_so >= 0 && i < g[k].rm_eo; i++) SORT(q[i]);
            }
            change = 1; faits++;
            int vide = g[0].rm_eo == g[0].rm_so;
            q += g[0].rm_eo;
            if (vide) { if (!*q) break; SORT(*q++); }
            if (!global || !*q) break;
        }
        if (change) {
            while (*q) SORT(*q++);
            SORT(0); n--;
            photo();
            unsigned mq = T[l].marques; int ch = T[l].choisie, avant = nb;
            remplace(l, "", 0);
            insere_texte(l, 0, o, NULL, NULL);
            T[l].marques = mq; T[l].choisie = ch;
            l += nb - avant; b += nb - avant;
            lig = l; col = 0;
            if (affiche_apres) printf("%s\n", T[l].s);
        }
        #undef SORT
        free(o); free(s);
    }
    regfree(&re);
    if (!faits) refus("motif introuvable");
}
static void regle(const char *p)
{
    static const struct { const char *l, *c; int *v, nombre; } opts[] = {
        { "autoindent", "ai", &o_ai, 0 }, { "ignorecase", "ic", &o_ic, 0 }, { "list", "list", &o_list, 0 }, { "number", "nu", &o_nu, 0 },
        { "showmode", "smd", &o_smd, 0 }, { "wrapscan", "ws", &o_ws, 0 }, { "shiftwidth", "sw", &o_sw, 1 }, { "tabstop", "ts", &o_ts, 1 },
    };
    char mot[64];
    int tout = !*p || !strcmp(p, "all");
    if (tout) {
        char s[256]; int n = 0;
        for (unsigned i = 0; i < 8; i++) n += opts[i].nombre ? snprintf(s + n, sizeof s - n, "%s=%d ", opts[i].l, *opts[i].v) : snprintf(s + n, sizeof s - n, "%s%s ", *opts[i].v ? "" : "no", opts[i].l);
        dit("%s", s);
        return;
    }
    while (*p) {
        int n = 0;
        while (*p == ' ') p++;
        while (*p && *p != ' ' && n < 63) mot[n++] = *p++;
        mot[n] = 0;
        if (!n) break;
        char *egal = strchr(mot, '='), *nom = mot;
        int non = 0, question = n && mot[n - 1] == '?';
        if (egal) *egal = 0;
        if (question) mot[n - 1] = 0;
        unsigned i = 0;
        for (;; nom = mot + 2, non = 1) {
            for (i = 0; i < 8 && strcmp(nom, opts[i].l) && strcmp(nom, opts[i].c); i++) { }
            if (i < 8 || non || strncmp(nom, "no", 2)) break;
        }
        if (i == 8) { erreur_cmd = 1; dit("option inconnue : %s", mot); return; }
        if (question || (opts[i].nombre && !egal)) dit(opts[i].nombre ? "%s=%d" : *opts[i].v ? "%s" : "no%s", opts[i].l, *opts[i].v);
        else if (opts[i].nombre) { int v = atoi(egal + 1); if (v > 0 && v <= 64) *opts[i].v = v; else refus("valeur incorrecte"); }
        else *opts[i].v = !non;
    }
}
static void montre(int a, int b, int num, int lst)
{
    for (int i = a; i <= b && i < nb; i++) {
        if (visuel) endwin();
        if (num) printf("%6d  ", i + 1);
        if (lst) { for (const unsigned char *s = (void *)T[i].s; *s; s++) if (*s == '\t') printf("^I"); else if (*s < 32) printf("^%c", *s + 64); else putchar(*s); printf("$\n"); }
        else printf("%s\n", T[i].s);
        lig = i;
    }
    fflush(stdout);
}
static void attend_retour(void)
{
    printf("[Entree pour continuer]"); fflush(stdout);
    char c;
    struct termios t, u;
    int est = !tcgetattr(0, &t);
    if (est) { u = t; u.c_lflag &= ~(ICANON | ECHO); tcsetattr(0, TCSANOW, &u); }
    if (tete_t >= nfile_t) read(0, &c, 1);
    if (est) tcsetattr(0, TCSANOW, &t);
    printf("\n");
    clearok(curscr, TRUE);
}
static void quitte(int force)
{
    if (modifie && !force) { refus("modifications non enregistrees (:q! pour les abandonner)"); return; }
    if (!force && iliste + 1 < nliste) { static int prevenu; if (!prevenu++) { erreur_cmd = 1; dit("encore %d fichiers a editer", nliste - iliste - 1); return; } }
    termine = 1;
}
/* texte saisi apres a, i ou c, jusqu'a un "." seul */
static void saisie_ex(int apres)
{
    char l[1024];
    while (lit_ligne_ex(l, sizeof l, 0) >= 0 && strcmp(l, ".")) { photo(); insere_ligne(apres, l, strlen(l)); lig = apres++; }
}
static int commence(const char *mot, const char *complet, int mini) { int n = strlen(mot); return n >= mini && !strncmp(mot, complet, n); }
static void execute_ex(char *cmd)
{
    const char *p = cmd;
    while (*p == ' ' || *p == ':') p++;
    if (*p == '"') return;
    int a = lig + 1, b, na = 0;
    if (*p == '%') { a = 1; b = nb; na = 2; p++; }
    else {
        if (adresse(&p, lig + 1, &a)) na = 1;
        b = a;
        while (*p == ',' || *p == ';') {
            int base = *p == ';' ? b : lig + 1;
            p++; a = b;
            if (!adresse(&p, base, &b)) b = base;
            na = 2;
        }
    }
    if (erreur_cmd) return;
    while (*p == ' ') p++;
    char mot[32]; int n = 0;
    if (isalpha(*p)) while (isalpha(*p) && n < 31) mot[n++] = *p++;
    else if (*p && strchr("!&<>=~", *p)) mot[n++] = *p++;
    mot[n] = 0;
    /* "k" et "s" peuvent coller leur argument */
    if (mot[0] == 'k' && n == 2) { p -= 1; mot[1] = 0; n = 1; }
    if (mot[0] == 's' && n > 1 && strchr("gp", mot[1])) { p -= n - 1; mot[1] = 0; n = 1; }
    int force = *p == '!' && mot[0] != '!';
    if (force) p++;
    while (*p == ' ') p++;
    if (na && (a < 0 || b < 0 || a > nb || b > nb || a > b)) { refus("adresse hors du fichier"); return; }
    int ia = a ? a - 1 : 0, ib = b ? b - 1 : 0;

    if (!mot[0]) {
        if (na) { lig = ib; col = 0; if (ex_mode) montre(lig, lig, o_nu, o_list); }
        else if (ex_mode && !*cmd && lig + 1 < nb) lig++, montre(lig, lig, o_nu, o_list);
        else if (*p) refus("commande inconnue");
        return;
    }
    if (commence(mot, "print", 1) || !strcmp(mot, "P")) montre(ia, ib, o_nu, o_list);
    else if (!strcmp(mot, "nu") || commence(mot, "number", 3)) montre(ia, ib, 1, o_list);
    else if (commence(mot, "list", 1)) montre(ia, ib, o_nu, 1);
    else if (!strcmp(mot, "=")) { if (ex_mode) printf("%d\n", na ? b : nb), fflush(stdout); else dit("%d", na ? b : nb); }
    else if (commence(mot, "delete", 1) || commence(mot, "yank", 1)) {
        if (!nb) return;
        int r = isalpha(*p) ? *p++ : 0;
        while (*p == ' ') p++;
        if (isdigit(*p)) { ia = ib; ib = ia + atoi(p) - 1; if (ib >= nb) ib = nb - 1; }
        if (mot[0] == 'y') range(r, texte_lignes(ia, ib), 1);
        else { photo(); range_retrait(r, texte_lignes(ia, ib), 1); retire_lignes(ia, ib - ia + 1); lig = ia < nb ? ia : nb ? nb - 1 : 0; col = 0; }
    } else if (commence(mot, "put", 2)) {
        int r = numero_reg(isalpha(*p) ? *p : 0), apres = na ? b : nb ? lig + 1 : 0;
        if (!reg[r].t) { refus("registre vide"); return; }
        photo();
        const char *t = reg[r].t;
        while (*t) { const char *f = strchr(t, '\n'); int k = f ? (int)(f - t) : (int)strlen(t); insere_ligne(apres, t, k); lig = apres++; t += k + (f != 0); }
    } else if (commence(mot, "copy", 2) || !strcmp(mot, "t") || commence(mot, "move", 1)) {
        int d; const char *q = p;
        if (!adresse(&q, lig + 1, &d) || d < 0 || d > nb) { refus("destination incorrecte"); return; }
        int k = ib - ia + 1;
        if (mot[0] == 'm' && d > ia && d <= ib) { refus("destination dans la zone deplacee"); return; }
        photo();
        char *t = texte_lignes(ia, ib), *s = t;
        if (mot[0] == 'm') { retire_lignes(ia, k); if (d > ib) d -= k; }
        while (*s) { char *f = strchr(s, '\n'); insere_ligne(d, s, f - s); lig = d++; s = f + 1; }
        free(t);
    } else if (commence(mot, "join", 1)) {
        if (!na || ia == ib) ib = ia + 1;
        if (ib >= nb) { refus("pas de ligne suivante"); return; }
        photo();
        for (int i = ib - ia; i; i--) {
            const char *s = T[ia + 1].s;
            if (!force) while (*s == ' ' || *s == '\t') s++;
            int k = lon(ia), blanc = !force && k && *s && T[ia].s[k - 1] != ' ' && *s != ')';
            T[ia].s = alloue(T[ia].s, k + strlen(s) + 2);
            if (blanc) T[ia].s[k++] = ' ';
            strcpy(T[ia].s + k, s);
            retire_lignes(ia + 1, 1);
        }
        lig = ia; col = 0;
    } else if (commence(mot, "substitute", 1)) substitue(ia, ib, p, 0);
    else if (!strcmp(mot, "&") || !strcmp(mot, "~")) substitue(ia, ib, p, 1);
    else if (commence(mot, "global", 1) || !strcmp(mot, "v")) {
        int inverse = mot[0] == 'v' || force, d = *p;
        if (!na) ia = 0, ib = nb - 1;
        if (!d || isalnum(d)) { refus("motif attendu"); return; }
        char m[256], suite[512]; regex_t r;
        p = lit_motif(p + 1, d, m, sizeof m);
        snprintf(suite, sizeof suite, "%s", *p ? p : "p");
        if (compile(&r, m)) return;
        for (int i = 0; i < nb; i++) T[i].choisie = i >= ia && i <= ib && (!regexec(&r, T[i].s, 0, NULL, 0)) != inverse;
        regfree(&r);
        photo();
        for (int i = 0; i < nb && !termine && !interrompu; i++) {
            if (!T[i].choisie) continue;
            T[i].choisie = 0; lig = i; col = 0;
            char c[512]; strcpy(c, suite);
            execute_ex(c);
            erreur_cmd = 0;
            i = -1;                          /* les lignes ont pu bouger */
        }
    } else if (commence(mot, "append", 1) || commence(mot, "insert", 1) || commence(mot, "change", 1)) {
        int apres = na ? b : nb ? lig + 1 : 0;
        if (mot[0] == 'i') apres = apres ? apres - 1 : 0;
        if (mot[0] == 'c' && nb) { photo(); range_retrait(0, texte_lignes(ia, ib), 1); retire_lignes(ia, ib - ia + 1); apres = ia; }
        saisie_ex(apres);
    } else if (commence(mot, "mark", 2) || !strcmp(mot, "k")) {
        if (!islower(*p) || !nb) { refus("marque incorrecte"); return; }
        for (int i = 0; i < nb; i++) T[i].marques &= ~(1u << (*p - 'a'));
        T[ib].marques |= 1u << (*p - 'a');
    } else if (commence(mot, "undo", 1)) annule();
    else if (!strcmp(mot, "<") || !strcmp(mot, ">")) {
        if (!nb) return;
        photo();
        for (int i = ia; i <= ib; i++) {
            int k = 0, x = 0;
            while (T[i].s[k] == ' ' || T[i].s[k] == '\t') x += largeur_de((unsigned char)T[i].s[k], x), k++;
            if (!T[i].s[k]) continue;
            x += mot[0] == '>' ? o_sw : -o_sw;
            if (x < 0) x = 0;
            char *s = alloue(NULL, x + strlen(T[i].s + k) + 1); int j = 0;
            while (x >= o_ts) s[j++] = '\t', x -= o_ts;
            while (x--) s[j++] = ' ';
            strcpy(s + j, T[i].s + k);
            free(T[i].s); T[i].s = s;
        }
        lig = ib; col = 0;
    } else if (!strcmp(mot, "!")) {
        char c[512]; int k = 0;
        for (const char *s = p; *s && k < 500; s++) {
            if (*s == '!' && (s == p || s[-1] != '\\')) { k += snprintf(c + k, sizeof c - k, "%s", dernier_filtre); }
            else if (*s == '%') k += snprintf(c + k, sizeof c - k, "%s", fichier);
            else c[k++] = *s;
        }
        c[k < 511 ? k : 511] = 0;
        snprintf(dernier_filtre, sizeof dernier_filtre, "%s", c);
        if (na) filtre(ia, ib, c);
        else {
            if (visuel) endwin();
            lance(c, NULL, NULL);
            if (visuel) attend_retour(); else if (!silencieux) printf("!\n");
        }
    } else if (commence(mot, "read", 1)) {
        int apres = na ? b : nb ? lig + 1 : 0;
        if (*p == '!') filtre(apres - 1, apres - 2, p + 1);
        else {
            const char *nom = *p ? p : fichier;
            photo();
            int avant = nb; long t = lit_fichier(nom, apres);
            if (t < 0) { erreur_cmd = 1; dit("%s: %s", nom, strerror(errno)); return; }
            lig = apres + nb - avant - 1; if (lig < 0) lig = 0;
            dit("\"%s\" %d lignes, %ld caracteres", nom, nb - avant, t);
        }
    } else if (commence(mot, "write", 1) || !strcmp(mot, "wq") || commence(mot, "xit", 1) || commence(mot, "exit", 3)) {
        int sortir = !strcmp(mot, "wq") || mot[0] == 'x' || mot[0] == 'e';
        if (!na) ia = 0, ib = nb - 1;
        if (*p == '!' && !force) {
            char e[] = "/tmp/viXXXXXX"; int f = mkstemp(e);
            if (f < 0) { refus("fichier temporaire impossible"); return; }
            ecrit_fd(f, ia, ib); close(f);
            if (visuel) endwin();
            lance(p + 1, e, NULL); unlink(e);
            if (visuel) attend_retour();
            return;
        }
        int ajout = p[0] == '>' && p[1] == '>';
        if (ajout) { p += 2; while (*p == ' ') p++; }
        const char *nom = *p ? p : fichier;
        if ((mot[0] == 'x' || mot[0] == 'e') && !modifie && !*p) { quitte(force); return; }
        if (!fichier[0] && *p) snprintf(fichier, sizeof fichier, "%s", p);
        if (ecrit_fichier(nom, ia, ib, ajout, force)) return;
        if (sortir) quitte(force);
    } else if (commence(mot, "quit", 1)) quitte(force);
    else if (commence(mot, "edit", 1)) {
        if (modifie && !force) { refus("modifications non enregistrees (:e! pour les abandonner)"); return; }
        char nom[PATH_MAX]; int aller = 0;
        if (*p == '+') { p++; aller = isdigit(*p) ? (int)strtol(p, (char **)&p, 10) : -1; while (*p == ' ') p++; }
        snprintf(nom, sizeof nom, "%s", *p == '#' ? autre : *p ? p : fichier);
        ouvre(nom);
        lig = aller < 0 ? nb - 1 : aller ? aller - 1 : 0;
        if (lig >= nb || lig < 0) lig = nb ? nb - 1 : 0;
    } else if (commence(mot, "next", 1) || commence(mot, "rewind", 3)) {
        if (modifie && !force) { refus("modifications non enregistrees"); return; }
        if (mot[0] == 'n') { if (iliste + 1 >= nliste) { refus("plus de fichier a editer"); return; } iliste++; }
        else iliste = 0;
        if (nliste) ouvre(liste[iliste]);
    } else if (commence(mot, "file", 1)) {
        if (*p) { strcpy(autre, fichier); snprintf(fichier, sizeof fichier, "%s", p); }
        dit("\"%s\"%s ligne %d sur %d", fichier, modifie ? " [modifie]" : "", nb ? lig + 1 : 0, nb);
    } else if (commence(mot, "set", 2)) regle(p);
    else if (commence(mot, "shell", 2)) { if (visuel) endwin(); lance("sh", NULL, NULL); if (visuel) clearok(curscr, TRUE); }
    else if (commence(mot, "visual", 2) || commence(mot, "open", 1)) {
        if (!ex_mode) { ouvre(*p ? p : fichier); return; }
        ex_mode = 0;
    } else if (commence(mot, "cd", 2) || commence(mot, "chdir", 3)) { const char *d = *p ? p : getenv("HOME"); if (!d || chdir(d)) refus("dossier inaccessible"); }
    else refus("commande inconnue");
}
/* une ligne de commande ex : sur la derniere ligne de l'ecran dans vi, sur l'entree standard sinon */
static int lit_ligne_ex(char *l, int cap_l, int invite)
{
    int n = 0;
    if (visuel && !ex_mode) {
        for (;;) {
            move(LINES - 1, 0); clrtoeol();
            if (invite) addch(invite);
            for (int i = n > COLS - 3 ? n - (COLS - 3) : 0; i < n; i++) addch((unsigned char)l[i]);
            refresh();
            int c = touche();
            if (c == 27 || c == 3) { interrompu = 0; return -1; }
            if (c == '\n' || c == '\r' || c == KEY_ENTER) break;
            if (c == KEY_BACKSPACE || c == 127 || c == 8) { if (!n) return -1; n--; }
            else if (c == 21) n = 0;
            else { if (c == 22) c = touche(); if (c < 256 && n < cap_l - 1) l[n++] = c; }
        }
        l[n] = 0;
        return n;
    }
    if (invite && !silencieux) { char x = invite; write(1, &x, 1); }
    for (;;) {
        char c;
        ssize_t r = read(0, &c, 1);
        if (r <= 0) { if (r < 0 && errno == EINTR && interrompu) return -1; if (!n) return -1; break; }
        if (c == '\n') break;
        if (n < cap_l - 1) l[n++] = c;
    }
    l[n] = 0;
    return n;
}

/* ---------- saisie dans vi ---------- */
static char *dernier_insere;
static int indentation(int l, char *d, int cap_d)
{
    int n = 0;
    while (n < cap_d - 1 && (T[l].s[n] == ' ' || T[l].s[n] == '\t')) d[n] = T[l].s[n], n++;
    d[n] = 0;
    return n;
}
/* mode insertion (ou remplacement) a la position courante, repete "fois" fois */
static void insertion(int fois, int remplacement)
{
    static char saisi[8192], efface[8192];
    int n = 0, l0 = lig, c0 = col, auto_n = 0, ne = 0;
    if (!nb) insere_ligne(0, "", 0);
    char ind[256];
    mode_affiche = remplacement ? "-- REMPLACE --" : "-- INSERTION --";
    message[0] = 0;
    for (;;) {
        affiche();
        int c = touche();
        if (c == 27 || c == 3) { interrompu = 0; break; }
        if (c == KEY_LEFT || c == KEY_RIGHT || c == KEY_UP || c == KEY_DOWN) {   /* les fleches commencent une nouvelle insertion */
            if (c == KEY_LEFT && col) col--; else if (c == KEY_RIGHT && col < lon(lig)) col++;
            else if (c == KEY_UP && lig) lig--; else if (c == KEY_DOWN && lig < nb - 1) lig++;
            if (col > lon(lig)) col = lon(lig);
            l0 = lig; c0 = col; n = 0; auto_n = 0; fois = 1;
            continue;
        }
        if (c == KEY_BACKSPACE || c == 127 || c == 8 || c == 23 || c == 21) {
            int cible;
            if (lig == l0) cible = c == 21 ? (col >= c0 ? c0 : 0) : -1;
            else cible = c == 21 ? 0 : -1;
            if (c == 23) { cible = col; while (cible && T[lig].s[cible - 1] == ' ') cible--; if (cible) { int m = isalnum((unsigned char)T[lig].s[cible - 1]); while (cible && T[lig].s[cible - 1] != ' ' && !!isalnum((unsigned char)T[lig].s[cible - 1]) == m) cible--; } if (lig == l0 && col > c0 && cible < c0) cible = c0; }
            else if (c != 21) cible = col - 1;
            if (col == 0) {
                if (lig > l0 && !remplacement) { col = lon(lig - 1); supprime(lig - 1, col, lig, 0); lig--; if (n) n--; }
                continue;
            }
            while (col > cible && col > 0) {
                if (remplacement && ne && lig == l0 && col > c0) { char x = efface[--ne]; col--; if (x) T[lig].s[col] = x; else supprime(lig, col, lig, col + 1); }
                else if (remplacement) col--;
                else supprime(lig, col - 1, lig, col), col--;
                if (n) n--;
            }
            if (lig == l0 && col < c0) c0 = col;
            continue;
        }
        if (c == 4 || c == 20) {                /* reculer ou avancer le retrait */
            int k = 0, x = 0;
            while (T[lig].s[k] == ' ' || T[lig].s[k] == '\t') x += largeur_de((unsigned char)T[lig].s[k], x), k++;
            x += c == 20 ? o_sw : -((x % o_sw) ? x % o_sw : o_sw);
            if (x < 0) x = 0;
            int j = 0; while (x >= o_ts && j < 200) ind[j++] = '\t', x -= o_ts; while (x-- > 0 && j < 250) ind[j++] = ' '; ind[j] = 0;
            int reste = col - k;
            supprime(lig, 0, lig, k); insere_texte(lig, 0, ind, NULL, NULL);
            col = j + (reste > 0 ? reste : 0);
            auto_n = 0;
            continue;
        }
        if (c == 22) { c = touche(); }
        else if (c == '\r' || c == KEY_ENTER) c = '\n';
        if (c > 255) continue;
        if (c == '\n') {
            int k = 0;
            if (o_ai) {
                k = indentation(lig, ind, sizeof ind);
                if (k > col) k = col, ind[k] = 0;
                if (auto_n && col == auto_n && lon(lig) == auto_n) remplace(lig, "", 0), col = 0;     /* ligne restee vide */
            }
            insere_texte(lig, col, "\n", &lig, &col);
            if (n < 8191) saisi[n++] = '\n';
            if (o_ai) {
                int z = 0; while (T[lig].s[z] == ' ' || T[lig].s[z] == '\t') z++;
                supprime(lig, 0, lig, z); insere_texte(lig, 0, ind, NULL, NULL);
                col = auto_n = k;
            }
            continue;
        }
        char t[2] = { (char)c, 0 };
        if (!c) continue;
        if (remplacement) {
            if (ne < 8191) efface[ne++] = col < lon(lig) ? T[lig].s[col] : 0;
            if (col < lon(lig)) T[lig].s[col] = c; else insere_texte(lig, col, t, NULL, NULL);
            col++;
        } else insere_texte(lig, col, t, &lig, &col);
        if (n < 8191) saisi[n++] = c;
    }
    saisi[n] = 0;
    if (auto_n && col == auto_n && lon(lig) == auto_n) remplace(lig, "", 0), col = 0;
    while (--fois > 0 && n) {
        if (remplacement) for (int i = 0; i < n; i++) { if (col < lon(lig)) supprime(lig, col, lig, col + 1); char t[2] = { saisi[i], 0 }; insere_texte(lig, col, t, &lig, &col); }
        else insere_texte(lig, col, saisi, &lig, &col);
    }
    free(dernier_insere); dernier_insere = copie(saisi, n);
    if (col) col--;
    mode_affiche = "";
}

/* ---------- mouvements ---------- */
static int classe(int c, int gros) { return c == ' ' || c == '\t' || !c ? 0 : gros || isalnum(c) || c == '_' || c > 127 ? 1 : 2; }
static int car(int l, int c) { return c < lon(l) ? (unsigned char)T[l].s[c] : 0; }
static int avance(int *l, int *c)            /* un caractere plus loin ; la fin de ligne compte pour un blanc */
{
    if (*c < lon(*l)) { (*c)++; if (*c < lon(*l)) return 1; if (*l + 1 < nb) return 1; return 1; }
    if (*l + 1 >= nb) return 0;
    (*l)++; *c = 0;
    return 1;
}
static int recule(int *l, int *c)
{
    if (*c > 0) { (*c)--; return 1; }
    if (!*l) return 0;
    (*l)--; *c = lon(*l);
    return 1;
}
static void mot_suivant(int *l, int *c, int gros)
{
    int k = classe(car(*l, *c), gros);
    if (k) while (classe(car(*l, *c), gros) == k && avance(l, c)) { }
    while (!classe(car(*l, *c), gros)) {
        if (!avance(l, c)) return;
        if (*c == 0 && !lon(*l)) return;            /* une ligne vide est un mot */
    }
}
static void mot_precedent(int *l, int *c, int gros)
{
    do { if (!recule(l, c)) return; if (*c == 0 && !lon(*l)) return; } while (!classe(car(*l, *c), gros));
    int k = classe(car(*l, *c), gros);
    while (*c > 0 && classe(car(*l, *c - 1), gros) == k) (*c)--;
}
static void fin_de_mot(int *l, int *c, int gros)
{
    do if (!avance(l, c)) return; while (!classe(car(*l, *c), gros));
    int k = classe(car(*l, *c), gros);
    while (classe(car(*l, *c + 1), gros) == k) (*c)++;
}
static int premier_non_blanc(int l) { int c = 0; while (car(l, c) == ' ' || car(l, c) == '\t') c++; if (c && c >= lon(l)) c--; return c; }
static int debut_phrase(int l, int c)
{
    if (!c && (!lon(l) || !l || !lon(l - 1))) return 1;
    if (!classe(car(l, c), 1)) return 0;
    int a = l, b = c, blancs = 0;
    while (recule(&a, &b)) {
        int x = car(a, b);
        if (!x || x == ' ' || x == '\t') { blancs = 1; if (!lon(a)) return 1; continue; }
        if (x == ')' || x == ']' || x == '"' || x == '\'') continue;
        return blancs && strchr(".!?", x);
    }
    return 1;
}
static int ligne_vide(int l) { return !lon(l) || T[l].s[0] == '{' || T[l].s[0] == '\f'; }
static int paire(int *l, int *c)
{
    static const char *p = "()[]{}";
    int i = *c, x;
    while (i < lon(*l) && !strchr(p, T[*l].s[i])) i++;
    if (i >= lon(*l)) return 0;
    x = T[*l].s[i];
    int k = strchr(p, x) - p, sens = k & 1 ? -1 : 1, y = p[k ^ 1], prof = 0, a = *l, b = i;
    do {
        int z = car(a, b);
        if (z == x) prof++; else if (z == y && !--prof) { *l = a; *c = b; return 1; }
    } while (sens > 0 ? avance(&a, &b) : recule(&a, &b));
    return 0;
}
/* recherche a partir du curseur, pour / ? n N */
static int cherche(const char *m, int *pl, int *pc, int sens)
{
    regex_t r;
    if (compile(&r, m)) return 0;
    int l = *pl;
    for (int k = 0; k <= nb; k++) {
        const char *s = T[l].s; regmatch_t g; int mieux = -1, a = 0;
        while (a <= lon(l) && !regexec(&r, s + a, 1, &g, a ? REG_NOTBOL : 0)) {
            int x = a + g.rm_so;
            if (x < lon(l) || !lon(l)) {
                if (sens > 0 && (k > 0 || x > *pc)) { mieux = x; break; }
                if (sens < 0 && (k > 0 || x < *pc)) mieux = x;
            }
            a = x + 1;
        }
        if (mieux >= 0) { *pl = l; *pc = mieux; regfree(&r); return 1; }
        l += sens;
        if (l >= nb) { if (!o_ws) break; l = 0; dit("la recherche reprend au debut"); }
        if (l < 0) { if (!o_ws) break; l = nb - 1; dit("la recherche reprend a la fin"); }
    }
    regfree(&r);
    refus("motif introuvable");
    return 0;
}
static int dern_f, dern_fc, dern_sens = 1;
static int dans_la_ligne(int cmd, int x, int n, int *c)
{
    int sens = cmd == 'f' || cmd == 't' ? 1 : -1, i = *c;
    if ((cmd == 't' || cmd == 'T') && car(lig, i + sens) == x) i += sens;
    for (; n; n--) {
        do i += sens; while (i >= 0 && i < lon(lig) && car(lig, i) != x);
        if (i < 0 || i >= lon(lig)) return 0;
    }
    *c = cmd == 't' ? i - 1 : cmd == 'T' ? i + 1 : i;
    return 1;
}
enum { EXCLUS = 1, INCLUS, LIGNES_ };
/* applique le mouvement "m" repete n fois (0 : pas de nombre) ; rend son genre, ou 0 */
static int mouvement(int m, int n, int op, int *pl, int *pc)
{
    int l = lig, c = col, k = n ? n : 1, genre = EXCLUS;
    switch (m) {
    case 'h': case KEY_LEFT: case 8: case KEY_BACKSPACE: case 127: if (!c) return 0; c = c > k ? c - k : 0; break;
    case 'l': case ' ': case KEY_RIGHT: if (c >= lon(l) - (op ? 0 : 1)) return 0; c += k; if (c > lon(l) - (op ? 0 : 1)) c = lon(l) - (op ? 0 : 1); break;
    case 'j': case 'k': case KEY_UP: case KEY_DOWN: case 10: case 14: case 16: {
        int d = m == 'k' || m == KEY_UP || m == 16 ? -k : k;
        if ((d < 0 && !l) || (d > 0 && l >= nb - 1)) return 0;
        l += d; if (l < 0) l = 0; if (l >= nb) l = nb - 1;
        c = voulue >= 1000000 ? lon(l) - 1 : octet_a_la_colonne(l, voulue);
        if (c >= lon(l)) c = lon(l) ? lon(l) - 1 : 0;
        genre = LIGNES_; break;
    }
    case '\r': case '+': case KEY_ENTER: case '-': case '_': {
        int d = m == '-' ? -k : m == '_' ? k - 1 : k;
        if (l + d < 0 || l + d >= nb) return 0;
        l += d; c = premier_non_blanc(l); genre = LIGNES_; break;
    }
    case '0': case KEY_HOME: c = 0; break;
    case '^': c = premier_non_blanc(l); break;
    case '$': case KEY_END: l += k - 1; if (l >= nb) return 0; c = lon(l) ? lon(l) - 1 : 0; genre = INCLUS; break;
    case '|': c = octet_a_la_colonne(l, k - 1); if (c >= lon(l)) c = lon(l) ? lon(l) - 1 : 0; break;
    case 'G': l = n ? n - 1 : nb - 1; if (l < 0 || l >= nb) return 0; c = premier_non_blanc(l); genre = LIGNES_; break;
    case 'w': case 'W': {
        int gros = m == 'W';
        if (op == 'c' && classe(car(l, c), gros)) {     /* "cw" s'arrete a la fin du mot */
            int cl = classe(car(l, c), gros);
            while (classe(car(l, c + 1), gros) == cl) c++;
            for (int i = 1; i < k; i++) fin_de_mot(&l, &c, gros);
            genre = INCLUS; break;
        }
        for (int i = 0; i < k; i++) {
            int al = l, ac = c;
            mot_suivant(&l, &c, gros);
            if (op && i == k - 1 && l > al) l = al, c = lon(al), (void)ac;     /* un operateur ne franchit pas la fin de ligne */
        }
        break;
    }
    case 'b': case 'B': while (k--) mot_precedent(&l, &c, m == 'B'); break;
    case 'e': case 'E': while (k--) fin_de_mot(&l, &c, m == 'E'); genre = INCLUS; break;
    case 'f': case 'F': case 't': case 'T': {
        int x = touche();
        if (x == 27) return 0;
        dern_f = m; dern_fc = x;
        if (!dans_la_ligne(m, x, k, &c)) return 0;
        genre = m == 'f' || m == 't' ? INCLUS : EXCLUS; break;
    }
    case ';': case ',': {
        int cmd = dern_f;
        if (!cmd) return 0;
        if (m == ',') cmd = cmd == 'f' ? 'F' : cmd == 'F' ? 'f' : cmd == 't' ? 'T' : 't';
        if (!dans_la_ligne(cmd, dern_fc, k, &c)) return 0;
        genre = cmd == 'f' || cmd == 't' ? INCLUS : EXCLUS; break;
    }
    case '%': if (!paire(&l, &c)) return 0; genre = INCLUS; break;
    case '{': case '}': {
        int d = m == '}' ? 1 : -1;
        while (k--) {
            while (l + d >= 0 && l + d < nb && ligne_vide(l)) l += d;
            do l += d; while (l > 0 && l < nb - 1 && !ligne_vide(l));
            if (l <= 0) { l = 0; break; }
            if (l >= nb - 1) { l = nb - 1; break; }
        }
        c = d > 0 && l == nb - 1 && !ligne_vide(l) ? (lon(l) ? lon(l) - (op ? 0 : 1) : 0) : 0;
        break;
    }
    case ')': case '(':
        while (k--) do { if (!(m == ')' ? avance(&l, &c) : recule(&l, &c))) break; } while (!debut_phrase(l, c));
        break;
    case 'H': case 'M': case 'L': {
        int y = -saut, der = haut;
        while (der < nb - 1 && y + rangees(der) + rangees(der + 1) <= LINES - 1) y += rangees(der++);
        l = m == 'H' ? haut + k - 1 : m == 'L' ? der - k + 1 : (haut + der) / 2;
        if (l < haut) l = haut; if (l > der) l = der;
        c = premier_non_blanc(l); genre = LIGNES_; break;
    }
    case '\'': case '`': {
        int x = touche(), trouve = -1, cc = 0;
        if (x == '\'' || x == '`') {
            if (prec_l < 0 || prec_l >= nb) return 0;
            trouve = prec_l; cc = prec_c;
        } else {
            if (!islower(x)) return 0;
            for (int i = 0; i < nb; i++) if (T[i].marques & (1u << (x - 'a'))) trouve = i;
            if (trouve < 0) { refus("marque absente"); return 0; }
            cc = marque_col[x - 'a'];
        }
        l = trouve;
        if (m == '\'') c = premier_non_blanc(l), genre = LIGNES_;
        else c = cc < lon(l) ? cc : lon(l) ? lon(l) - 1 : 0;
        break;
    }
    case '/': case '?': case 'n': case 'N': {
        static int sens_recherche = 1;
        char motif[256] = "";
        int s;
        if (m == '/' || m == '?') {
            if (lit_ligne_ex(motif, sizeof motif, m) < 0) return 0;
            s = sens_recherche = m == '/' ? 1 : -1;
            if (*motif && motif[strlen(motif) - 1] == m && (strlen(motif) < 2 || motif[strlen(motif) - 2] != '\\')) motif[strlen(motif) - 1] = 0;
        } else s = m == 'n' ? sens_recherche : -sens_recherche;
        while (k--) if (!cherche(motif, &l, &c, s)) return 0;
        break;
    }
    default: return 0;
    }
    *pl = l; *pc = c;
    return genre;
}
static void colle(int r, int apres, int k)
{
    if (!reg[r].t) { refus("registre vide"); return; }
    photo();
    if (reg[r].lignes) {
        int a = nb ? lig + apres : 0, premiere = a;
        while (k--) { const char *t = reg[r].t; while (*t) { const char *f = strchr(t, '\n'); int n = f ? (int)(f - t) : (int)strlen(t); insere_ligne(a++, t, n); t += n + (f != 0); } }
        lig = premiere; col = premier_non_blanc(lig);
    } else {
        if (!nb) insere_ligne(0, "", 0);
        int c = col + (apres && lon(lig) ? 1 : 0), l = lig, fl = lig, fc = c;
        while (k--) insere_texte(fl, fc, reg[r].t, &fl, &fc);
        if (strchr(reg[r].t, '\n')) lig = l, col = c;
        else lig = fl, col = fc ? fc - 1 : 0;
    }
}
static void operateur(int op, int r, int l1, int c1, int l2, int c2, int genre)
{
    if (l2 < l1 || (l2 == l1 && c2 < c1)) { int t = l1; l1 = l2; l2 = t; t = c1; c1 = c2; c2 = t; }
    if (op == '>' || op == '<' || op == '!') {
        if (op == '!') {
            char l[256];
            if (lit_ligne_ex(l, sizeof l, '!') < 0 || !*l) return;
            snprintf(dernier_filtre, sizeof dernier_filtre, "%s", l);
            filtre(l1, l2, l);
        } else {
            char cmd[64];
            snprintf(cmd, sizeof cmd, "%d,%d%c", l1 + 1, l2 + 1, op);
            execute_ex(cmd);
        }
        lig = l1; col = premier_non_blanc(lig);
        return;
    }
    if (genre == INCLUS) c2 = c2 < lon(l2) ? c2 + 1 : c2;
    /* un mouvement exclusif qui finit en colonne 0 s'arrete a la fin de la ligne precedente */
    if (genre == EXCLUS && l2 > l1 && !c2) { l2--; c2 = lon(l2); if (c1 <= premier_non_blanc(l1)) genre = LIGNES_; }
    if (genre == LIGNES_) {
        if (op == 'y') { range(r, texte_lignes(l1, l2), 1); if (l1 < lig) lig = l1; if (l2 - l1 > 4) dit("%d lignes copiees", l2 - l1 + 1); return; }
        photo();
        range_retrait(r, texte_lignes(l1, l2), 1);
        if (op == 'c') {
            char ind[256] = "";
            if (o_ai) indentation(l1, ind, sizeof ind);
            retire_lignes(l1, l2 - l1 + 1);
            insere_ligne(l1, ind, strlen(ind)); lig = l1; col = lon(lig);
            insertion(1, 0);
        } else {
            retire_lignes(l1, l2 - l1 + 1);
            lig = l1 < nb ? l1 : nb ? nb - 1 : 0; col = premier_non_blanc(lig);
        }
        return;
    }
    if (op == 'y') { range(r, extrait(l1, c1, l2, c2), 0); lig = l1; col = c1; return; }
    photo();
    range_retrait(r, extrait(l1, c1, l2, c2), 0);
    supprime(l1, c1, l2, c2);
    lig = l1; col = c1;
    if (op == 'c') insertion(1, 0);
}
static void defilement(int c, int n)
{
    int h = LINES - 1, k;
    static int demi;
    if (c == 4 || c == 21) { if (n) demi = n; k = demi ? demi : h / 2; }
    else if (c == 5 || c == 25) k = n ? n : 1;
    else k = (h > 2 ? h - 2 : 1) * (n ? n : 1);
    int bas = c == 4 || c == 5 || c == 6 || c == KEY_NPAGE;
    haut += bas ? k : -k;
    if (haut > nb - 1) haut = nb - 1;
    if (haut < 0) haut = 0;
    saut = 0;
    if (c == 5 || c == 25) { if (lig < haut) lig = haut; if (lig >= haut + h) lig = haut + h - 1; }
    else lig += bas ? k : -k;
    if (lig >= nb) lig = nb ? nb - 1 : 0;
    if (lig < 0) lig = 0;
    col = premier_non_blanc(lig);
}

/* une commande du mode vi */
static void commande(void)
{
    int n = 0, n2 = 0, r = 0, op = 0, c;
    nenr = 0; photo_prise = 0; erreur_cmd = 0;
    int etat_avant = modifie;
    c = touche();
    message[0] = 0;
    for (;;) {
        while (isdigit(c) && (c != '0' || n)) n = n * 10 + c - '0', c = touche();
        if (c != '"') break;
        r = touche(); c = touche();
    }
    if (c && c < 128 && strchr("dcy<>!", c)) {
        op = c; c = touche();
        while (isdigit(c) && (c != '0' || n2)) n2 = n2 * 10 + c - '0', c = touche();
        if (n2) n = (n ? n : 1) * n2;
    }
    if (n > 1000000) n = 1000000;
    int k = n ? n : 1, l2 = lig, c2 = col, genre;
    if (op) {
        if (!nb) { if (op == 'c') { photo(); insertion(1, 0); } goto fin; }
        if (c == op) { l2 = lig + k - 1; if (l2 >= nb) l2 = nb - 1; operateur(op, r, lig, 0, l2, 0, LIGNES_); }
        else if ((genre = mouvement(c, n, op, &l2, &c2))) operateur(op, r, lig, col, l2, c2, genre);
        else if (c != 27) beep();
        goto fin;
    }
    switch (c) {
    case 27: break;
    case 'i': case KEY_IC: photo(); insertion(k, 0); break;
    case 'a': photo(); if (lon(lig)) col++; insertion(k, 0); break;
    case 'I': photo(); col = premier_non_blanc(lig); insertion(k, 0); break;
    case 'A': photo(); col = lon(lig); insertion(k, 0); break;
    case 'R': photo(); insertion(k, 1); break;
    case 'o': case 'O': {
        photo();
        char ind[256] = "";
        if (o_ai && nb) indentation(lig, ind, sizeof ind);
        lig = !nb ? 0 : c == 'o' ? lig + 1 : lig;
        insere_ligne(lig, ind, strlen(ind)); col = lon(lig);
        insertion(k, 0);
        break;
    }
    case 'x': case KEY_DC: if (lon(lig)) operateur('d', r, lig, col, lig, col + k < lon(lig) ? col + k : lon(lig), EXCLUS); break;
    case 'X': if (col) operateur('d', r, lig, col - k > 0 ? col - k : 0, lig, col, EXCLUS); break;
    case 's': photo(); if (nb) operateur('c', r, lig, col, lig, col + k < lon(lig) ? col + k : lon(lig), EXCLUS); else insertion(1, 0); break;
    case 'S': photo(); if (nb) operateur('c', r, lig, 0, lig + k - 1 < nb ? lig + k - 1 : nb - 1, 0, LIGNES_); else insertion(1, 0); break;
    case 'D': case 'C': if (nb) operateur(c == 'D' ? 'd' : 'c', r, lig, col, lig, lon(lig), EXCLUS); break;
    case 'Y': if (nb) operateur('y', r, lig, 0, lig + k - 1 < nb ? lig + k - 1 : nb - 1, 0, LIGNES_); break;
    case 'p': colle(numero_reg(r), 1, k); break;
    case 'P': colle(numero_reg(r), 0, k); break;
    case 'J': { char cmd[64]; if (lig + 1 >= nb) { beep(); break; } int fin = lig + (k < 2 ? 1 : k - 1); if (fin >= nb) fin = nb - 1; int at = lon(lig); snprintf(cmd, sizeof cmd, "%d,%dj", lig + 1, fin + 1); execute_ex(cmd); col = at < lon(lig) ? at : lon(lig) - 1; break; }
    case 'r': {
        int x = touche();
        if (x == 27) break;
        if (col + k > lon(lig)) { beep(); break; }
        photo();
        if (x == '\r' || x == '\n') { supprime(lig, col, lig, col + k); insere_texte(lig, col, "\n", &lig, &col); }
        else { for (int i = 0; i < k; i++) T[lig].s[col + i] = x; col += k - 1; }
        break;
    }
    case '~':
        if (!lon(lig)) break;
        photo();
        while (k-- && col < lon(lig)) {
            unsigned char x = T[lig].s[col];
            T[lig].s[col] = islower(x) ? toupper(x) : tolower(x);
            col++;
        }
        break;
    case 'u': annule(); break;
    case '.': {
        const int *dern = point; int ndern = npoint;
        if (!ndern) { beep(); break; }
        int t[4096], m = 0, i = 0;
        /* un nombre tape avant "." remplace celui de la commande repetee */
        if (n) { if (dern[0] == '"') t[m++] = dern[0], t[m++] = dern[1], i = 2; while (i < ndern && isdigit(dern[i]) && dern[i] != '0') { i++; while (i < ndern && isdigit(dern[i])) i++; }
            char num[16]; int ln = snprintf(num, sizeof num, "%d", n); for (int j = 0; j < ln; j++) t[m++] = num[j]; }
        while (i < ndern && m < 4096) t[m++] = dern[i++];
        nenr = 0;
        pousse(t, m);
        return;
    }
    case '@': {
        int x = touche(), ri = numero_reg(x);
        if (!ri || !reg[ri].t) { beep(); break; }
        int t[4096], m = 0;
        for (const char *s = reg[ri].t; *s && m < 4096; s++) t[m++] = (unsigned char)*s;
        while (k--) pousse(t, m);
        nenr = 0;
        return;
    }
    case 'U': {
        if (lig_u != lig || !ligne_u) { beep(); break; }
        photo();
        char *s = copie(T[lig].s, lon(lig));
        remplace(lig, ligne_u, strlen(ligne_u)); free(ligne_u); ligne_u = s; col = 0;
        break;
    }
    case 'm': {
        int x = touche();
        if (!islower(x) || !nb) break;
        for (int i = 0; i < nb; i++) T[i].marques &= ~(1u << (x - 'a'));
        T[lig].marques |= 1u << (x - 'a'); marque_col[x - 'a'] = col;
        break;
    }
    case 'z': {
        int x = touche(), h = LINES - 1;
        if (n) lig = n - 1 < nb ? n - 1 : nb - 1;
        haut = x == '.' ? lig - h / 2 : x == '-' ? lig - h + 1 : lig;
        if (haut < 0) haut = 0;
        saut = 0;
        break;
    }
    case 4: case 21: case 5: case 25: case 6: case 2: case KEY_NPAGE: case KEY_PPAGE: defilement(c, n); break;
    case 12: clearok(curscr, TRUE); break;
    case 7: execute_ex((char[]){ "file" }); break;
    case ':': {
        char l[512];
        if (lit_ligne_ex(l, sizeof l, ':') < 0) break;
        move(LINES - 1, 0); clrtoeol(); refresh();
        int avant = nb;
        execute_ex(l);
        if (avant != nb && !message[0] && abs(nb - avant) > 4) dit("%d lignes", nb);
        nenr = 0;
        break;
    }
    case 'Z': if (touche() == 'Z') execute_ex((char[]){ "x" }); break;
    case 'Q': endwin(); ex_mode = 1; visuel = 0; break;
    case 3: interrompu = 0; beep(); break;
    default:
        if ((genre = mouvement(c, n, 0, &l2, &c2))) {
            if (strchr("G/?nN%{}()HML'`", c < 128 && c ? c : 1)) prec_l = lig, prec_c = col;
            lig = l2; col = c2;
            if (c == 'j' || c == 'k' || c == KEY_UP || c == KEY_DOWN || c == 14 || c == 16 || c == 10) return;    /* la colonne visee reste */
            voulue = c == '$' || c == KEY_END ? 1000000 : colonne_ecran(lig, col);
            return;
        }
        beep();
    }
fin:
    if (lig >= nb) lig = nb ? nb - 1 : 0;
    if (col >= lon(lig)) col = lon(lig) ? lon(lig) - 1 : 0;
    if (lig < 0) lig = 0;
    voulue = colonne_ecran(lig, col);
    if (modifie != etat_avant && photo_prise && c != 'u' && c != '.' && c != ':') {     /* memoriser pour "." */
        memcpy(point, enregistre, nenr * sizeof *point); npoint = nenr;
    }
}
static void interruption(int s) { interrompu = 1; }
static void initialise(void)
{
    const char *e = getenv("EXINIT");
    char l[512];
    if (e) { snprintf(l, sizeof l, "%s", e); execute_ex(l); return; }
    const char *h = getenv("HOME");
    char ch[PATH_MAX]; struct stat s;
    snprintf(ch, sizeof ch, "%s/.exrc", h ? h : "");
    if (!h || stat(ch, &s) || s.st_uid != geteuid() || (s.st_mode & 022)) return;      /* un fichier d'autrui n'est pas lu */
    FILE *f = fopen(ch, "r");
    if (!f) return;
    while (fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; if (*l) execute_ex(l); }
    fclose(f);
}
int main(int ac, char **av)
{
    const char *nom = strrchr(av[0], '/'); nom = nom ? nom + 1 : av[0];
    ex_mode = !strcmp(nom, "ex");
    lecture_seule = !strcmp(nom, "view");
    char *apres = NULL;
    int i = 1;
    for (; i < ac; i++) {
        if (!strcmp(av[i], "-s") || !strcmp(av[i], "-")) silencieux = 1;
        else if (!strcmp(av[i], "-R")) lecture_seule = 1;
        else if (!strcmp(av[i], "-v")) ex_mode = 0;
        else if (!strcmp(av[i], "-c") && i + 1 < ac) apres = av[++i];
        else if (av[i][0] == '+') apres = av[i][1] ? av[i] + 1 : "$";
        else if (!strcmp(av[i], "--")) { i++; break; }
        else if (av[i][0] == '-') { dprintf(2, "usage: %s [-R] [-s] [-v] [-c commande] [fichier...]\n", nom); return 2; }
        else break;
    }
    liste = av + i; nliste = ac - i;
    struct sigaction sa;
    memset(&sa, 0, sizeof sa); sa.sa_handler = interruption; sigaction(SIGINT, &sa, NULL);
    signal(SIGQUIT, SIG_IGN);
    if (!silencieux) initialise();
    ouvre(nliste ? liste[0] : "");
    if (!ex_mode && lig >= nb) lig = 0;
    if (ex_mode && nb) lig = nb - 1;
    if (apres) { char l[512]; snprintf(l, sizeof l, "%s", apres); execute_ex(l); }
    while (!termine) {
        if (ex_mode) {
            char l[1024];
            interrompu = 0; erreur_cmd = 0; photo_prise = 0;
            if (lit_ligne_ex(l, sizeof l, ':') < 0) {
                if (interrompu) continue;
                if (modifie) { if (!silencieux) dit("modifications non enregistrees"); code_sortie = 1; }
                break;
            }
            execute_ex(l);
            if (erreur_cmd && silencieux) code_sortie = 1;
            continue;
        }
        if (!visuel) {
            if (!initscr()) return 1;
            visuel = 1;
            cbreak(); noecho(); nonl(); keypad(stdscr, TRUE);
        }
        affiche();
        commande();
        interrompu = 0;
    }
    if (visuel) endwin();
    return code_sortie;
}
