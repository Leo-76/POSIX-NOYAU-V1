/* chess : les echecs avec toutes les regles de deplacement (roque, prise en passant, promotion).
   chess -p profondeur [position FEN] compte les positions atteintes, pour verifier les coups. */
#include "jeux.h"

struct pos { char c[64]; int blanc, roque, ep; };       /* c[0] = a8 ; roque : 1 K, 2 Q, 4 k, 8 q */
struct coup { unsigned char de, vers; char promo; };

static int couleur(char c) { return c == '.' ? -1 : isupper((unsigned char)c) ? 1 : 0; }
static int dedans(int x, int y) { return x >= 0 && x < 8 && y >= 0 && y < 8; }
static const int cavalier[8][2] = { { 1, 2 }, { 2, 1 }, { -1, 2 }, { -2, 1 }, { 1, -2 }, { 2, -1 }, { -1, -2 }, { -2, -1 } };
static const int rayons[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };

/* la case q est-elle attaquee par le camp donne ? */
static int attaquee(const struct pos *p, int q, int blanc)
{
    int x = q % 8, y = q / 8, dy = blanc ? 1 : -1;       /* un pion blanc attaque vers le haut */
    for (int d = -1; d <= 1; d += 2)
        if (dedans(x + d, y + dy) && p->c[8 * (y + dy) + x + d] == (blanc ? 'P' : 'p')) return 1;
    for (int i = 0; i < 8; i++) {
        int a = x + cavalier[i][0], b = y + cavalier[i][1];
        if (dedans(a, b) && p->c[8 * b + a] == (blanc ? 'N' : 'n')) return 1;
        a = x + rayons[i][0]; b = y + rayons[i][1];
        if (dedans(a, b) && p->c[8 * b + a] == (blanc ? 'K' : 'k')) return 1;
        while (dedans(a, b) && p->c[8 * b + a] == '.') a += rayons[i][0], b += rayons[i][1];
        if (!dedans(a, b)) continue;
        char c = p->c[8 * b + a];
        if (couleur(c) != blanc) continue;
        c = tolower((unsigned char)c);
        if (c == 'q' || c == (i < 4 ? 'r' : 'b')) return 1;
    }
    return 0;
}
static int en_echec(const struct pos *p, int blanc)
{
    for (int i = 0; i < 64; i++) if (p->c[i] == (blanc ? 'K' : 'k')) return attaquee(p, i, !blanc);
    return 0;
}
static void applique(struct pos *p, struct coup m)
{
    char c = p->c[m.de], type = tolower((unsigned char)c);
    if (type == 'p' && m.vers == p->ep) p->c[m.vers + (p->blanc ? 8 : -8)] = '.';
    p->ep = -1;
    if (type == 'p' && abs(m.vers - m.de) == 16) p->ep = (m.vers + m.de) / 2;
    if (type == 'k' && m.vers - m.de == 2) p->c[m.de + 1] = p->c[m.de + 3], p->c[m.de + 3] = '.';
    if (type == 'k' && m.de - m.vers == 2) p->c[m.de - 1] = p->c[m.de - 4], p->c[m.de - 4] = '.';
    p->c[m.vers] = m.promo ? (p->blanc ? toupper((unsigned char)m.promo) : m.promo) : c;
    p->c[m.de] = '.';
    static const struct { int c, bit; } coins[] = { { 60, 3 }, { 63, 1 }, { 56, 2 }, { 4, 12 }, { 7, 4 }, { 0, 8 } };
    for (int i = 0; i < 6; i++) if (m.de == coins[i].c || m.vers == coins[i].c) p->roque &= ~coins[i].bit;
    p->blanc = !p->blanc;
}
static void ajoute(struct coup *l, int *n, int de, int vers, int pion)
{
    if (pion && (vers < 8 || vers >= 56))
        for (const char *s = "qrbn"; *s; s++) l[(*n)++] = (struct coup){ de, vers, *s };
    else l[(*n)++] = (struct coup){ de, vers, 0 };
}
static int coups(const struct pos *p, struct coup *legaux)
{
    struct coup l[256];
    int n = 0, moi = p->blanc;
    for (int i = 0; i < 64; i++) {
        if (couleur(p->c[i]) != moi) continue;
        int x = i % 8, y = i / 8;
        char t = tolower((unsigned char)p->c[i]);
        if (t == 'p') {
            int dy = moi ? -1 : 1, depart = moi ? 6 : 1;
            if (dedans(x, y + dy) && p->c[i + 8 * dy] == '.') {
                ajoute(l, &n, i, i + 8 * dy, 1);
                if (y == depart && p->c[i + 16 * dy] == '.') ajoute(l, &n, i, i + 16 * dy, 1);
            }
            for (int d = -1; d <= 1; d += 2) {
                if (!dedans(x + d, y + dy)) continue;
                int v = i + 8 * dy + d;
                if (couleur(p->c[v]) == !moi || v == p->ep) ajoute(l, &n, i, v, 1);
            }
        } else if (t == 'n' || t == 'k') {
            for (int k = 0; k < 8; k++) {
                int a = x + (t == 'n' ? cavalier : rayons)[k][0], b = y + (t == 'n' ? cavalier : rayons)[k][1];
                if (dedans(a, b) && couleur(p->c[8 * b + a]) != moi) ajoute(l, &n, i, 8 * b + a, 0);
            }
        } else {
            for (int k = t == 'b' ? 4 : 0; k < (t == 'r' ? 4 : 8); k++) {
                int a = x + rayons[k][0], b = y + rayons[k][1];
                for (; dedans(a, b); a += rayons[k][0], b += rayons[k][1]) {
                    int v = 8 * b + a;
                    if (couleur(p->c[v]) == moi) break;
                    ajoute(l, &n, i, v, 0);
                    if (p->c[v] != '.') break;
                }
            }
        }
    }
    int r = moi ? 60 : 4, droits = moi ? p->roque : p->roque >> 2;
    if (p->c[r] == (moi ? 'K' : 'k') && !attaquee(p, r, !moi)) {
        if ((droits & 1) && p->c[r + 1] == '.' && p->c[r + 2] == '.' && p->c[r + 3] == (moi ? 'R' : 'r') && !attaquee(p, r + 1, !moi)) ajoute(l, &n, r, r + 2, 0);
        if ((droits & 2) && p->c[r - 1] == '.' && p->c[r - 2] == '.' && p->c[r - 3] == '.' && p->c[r - 4] == (moi ? 'R' : 'r') && !attaquee(p, r - 1, !moi)) ajoute(l, &n, r, r - 2, 0);
    }
    int k = 0;
    for (int i = 0; i < n; i++) {
        struct pos q = *p;
        applique(&q, l[i]);
        if (!en_echec(&q, moi)) legaux[k++] = l[i];
    }
    return k;
}
static long compte(const struct pos *p, int prof)
{
    struct coup l[256];
    int n = coups(p, l);
    if (prof <= 1) return n;
    long s = 0;
    for (int i = 0; i < n; i++) {
        struct pos q = *p;
        applique(&q, l[i]);
        s += compte(&q, prof - 1);
    }
    return s;
}
static int valeur(char c)
{
    switch (tolower((unsigned char)c)) {
    case 'p': return 100;
    case 'n': return 300;
    case 'b': return 310;
    case 'r': return 500;
    case 'q': return 900;
    }
    return 0;
}
static int note(const struct pos *p)
{
    int s = 0;
    for (int i = 0; i < 64; i++) {
        int c = couleur(p->c[i]);
        if (c < 0) continue;
        int x = i % 8, y = i / 8, centre = 14 - abs(2 * x - 7) - abs(2 * y - 7);
        char t = tolower((unsigned char)p->c[i]);
        int v = valeur(t) + (t == 'n' || t == 'b' ? 2 * centre : t == 'p' ? (c ? 6 - y : y - 1) * 3 + centre / 2 : 0);
        s += c == p->blanc ? v : -v;
    }
    return s;
}
static int cherche(const struct pos *p, int prof, int a, int b)
{
    struct coup l[256];
    if (prof <= -4) return note(p);
    if (prof <= 0) {                                    /* au fond, on poursuit les seules prises */
        int s = note(p);
        if (s >= b) return s;
        if (s > a) a = s;
    }
    int n = coups(p, l);
    if (!n) return en_echec(p, p->blanc) ? -30000 - prof : 0;
    for (int pr = 1; pr >= 0; pr--)                     /* les prises d'abord */
        for (int i = 0; i < n; i++) {
            if ((p->c[l[i].vers] != '.') != pr || (prof <= 0 && !pr)) continue;
            struct pos q = *p;
            applique(&q, l[i]);
            int v = -cherche(&q, prof - 1, -b, -a);
            if (v > a) a = v;
            if (a >= b) return a;
        }
    return a;
}
static void depuis_fen(struct pos *p, const char *f)
{
    int i = 0;
    memset(p->c, '.', 64);
    for (; *f && *f != ' '; f++) {
        if (isdigit((unsigned char)*f)) i += *f - '0';
        else if (*f != '/' && i < 64) p->c[i++] = *f;
    }
    while (*f == ' ') f++;
    p->blanc = *f != 'b';
    if (*f) f++;
    while (*f == ' ') f++;
    p->roque = 0;
    for (; *f && *f != ' '; f++) p->roque |= *f == 'K' ? 1 : *f == 'Q' ? 2 : *f == 'k' ? 4 : *f == 'q' ? 8 : 0;
    while (*f == ' ') f++;
    p->ep = f[0] >= 'a' && f[0] <= 'h' && f[1] >= '1' && f[1] <= '8' ? 8 * ('8' - f[1]) + f[0] - 'a' : -1;
}
static void texte(struct coup m, char *t)
{
    sprintf(t, "%c%d%c%d", 'a' + m.de % 8, 8 - m.de / 8, 'a' + m.vers % 8, 8 - m.vers / 8);
    if (m.promo) t[4] = m.promo, t[5] = 0;
}
JEU(chess)
{
    struct pos p;
    depuis_fen(&p, ac > 3 ? av[3] : "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -");
    if (ac > 2 && !strcmp(av[1], "-p")) { printf("%ld\n", compte(&p, atoi(av[2]))); return 0; }
    char t[64], nom[8];
    puts("Vous avez les blancs (majuscules). Coups comme e2e4, promotion e7e8q.");
    for (int tours = 0; tours < 400; tours++) {
        for (int y = 0; y < 8; y++) {
            printf("%d", 8 - y);
            for (int x = 0; x < 8; x++) printf(" %c", p.c[8 * y + x]);
            putchar('\n');
        }
        puts("  a b c d e f g h");
        struct coup l[256];
        int n = coups(&p, l), c = -1;
        if (!n) { puts(!en_echec(&p, p.blanc) ? "pat" : p.blanc ? "echec et mat : j'ai gagne" : "echec et mat : vous avez gagne"); return 0; }
        if (en_echec(&p, p.blanc)) puts("echec");
        if (p.blanc) {
            while (c < 0) {
                if (!demande("coup : ", t, sizeof t)) return 0;
                for (int i = 0; i < n; i++) {
                    texte(l[i], nom);
                    if (!strcmp(nom, t)) c = i;
                }
                if (c < 0) puts("coup impossible");
            }
        } else {
            int meilleur = -100000;
            for (int i = 0; i < n; i++) {
                struct pos q = p;
                applique(&q, l[i]);
                int v = -cherche(&q, 2, -100000, -meilleur);
                if (v > meilleur) meilleur = v, c = i;
            }
            texte(l[c], nom);
            printf("je joue %s\n", nom);
        }
        applique(&p, l[c]);
    }
    puts("partie nulle");
    return 0;
}
