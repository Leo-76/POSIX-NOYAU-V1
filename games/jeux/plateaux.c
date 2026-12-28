/* ttt, cubic, reversi, checkers, backgammon */
#include "jeux.h"

/* --- alignements : ttt (3x3) et cubic (4x4x4) --- */
static char cases[64];
static int lignes[80][4], nlignes, cote;
static void cherche_lignes(int dim)
{
    int total = dim == 2 ? cote * cote : cote * cote * cote;
    nlignes = 0;
    for (int d = 0; d < 27; d++) {
        int dx = d % 3 - 1, dy = d / 3 % 3 - 1, dz = d / 9 - 1;
        if (dim == 2 && dz) continue;
        /* un seul des deux sens */
        if (!(dz > 0 || (!dz && (dy > 0 || (!dy && dx > 0))))) continue;
        for (int c = 0; c < total; c++) {
            int x = c % cote, y = c / cote % cote, z = c / (cote * cote), k;
            for (k = 0; k < cote; k++) {
                int a = x + k * dx, b = y + k * dy, e = z + k * dz;
                if (a < 0 || a >= cote || b < 0 || b >= cote || e < 0 || e >= (dim == 2 ? 1 : cote)) break;
                lignes[nlignes][k] = a + cote * (b + cote * e);
            }
            if (k == cote) nlignes++;
        }
    }
}
static int aligne(char c)
{
    for (int i = 0; i < nlignes; i++) {
        int k = 0;
        while (k < cote && cases[lignes[i][k]] == c) k++;
        if (k == cote) return 1;
    }
    return 0;
}
static int minimax(char moi, char lui)
{
    if (aligne(lui)) return -1;
    int meilleur = -2;
    for (int i = 0; i < 9; i++) {
        if (cases[i] != '.') continue;
        cases[i] = moi;
        int v = -minimax(lui, moi);
        cases[i] = '.';
        if (v > meilleur) meilleur = v;
    }
    return meilleur == -2 ? 0 : meilleur;
}
static int libres(int n) { int k = 0; for (int i = 0; i < n; i++) k += cases[i] == '.'; return k; }

JEU(ttt)
{
    (void)ac; (void)av;
    cote = 3;
    cherche_lignes(2);
    memset(cases, '.', 9);
    char t[64];
    puts("Vous jouez X. Cases de 1 a 9.");
    for (;;) {
        for (int i = 0; i < 9; i += 3) printf("%c %c %c\n", cases[i], cases[i + 1], cases[i + 2]);
        if (aligne('O')) { puts("j'ai gagne"); return 0; }
        if (!libres(9)) { puts("partie nulle"); return 0; }
        int c;
        do {
            if (!demande("case : ", t, sizeof t)) return 0;
            c = atoi(t) - 1;
        } while (c < 0 || c > 8 || cases[c] != '.');
        cases[c] = 'X';
        if (aligne('X')) { puts("vous avez gagne"); return 0; }
        int meilleur = -2, choix = -1;
        for (int i = 0; i < 9; i++) {
            if (cases[i] != '.') continue;
            cases[i] = 'O';
            int v = -minimax('X', 'O');
            cases[i] = '.';
            if (v > meilleur) meilleur = v, choix = i;
        }
        if (choix >= 0) cases[choix] = 'O';
    }
}

/* valeur d'une case vide : ce qu'elle apporte aux alignements encore ouverts */
static long interet(int c)
{
    static const long attaque[4] = { 1, 10, 100, 1000000 }, defense[4] = { 1, 8, 80, 100000 };
    long s = 0;
    for (int i = 0; i < nlignes; i++) {
        int x = 0, o = 0, dedans = 0;
        for (int k = 0; k < 4; k++) {
            dedans |= lignes[i][k] == c;
            x += cases[lignes[i][k]] == 'X';
            o += cases[lignes[i][k]] == 'O';
        }
        if (!dedans) continue;
        if (!x) s += attaque[o];
        if (!o) s += defense[x];
    }
    return s;
}
JEU(cubic)
{
    (void)ac; (void)av;
    cote = 4;
    cherche_lignes(3);
    memset(cases, '.', 64);
    char t[64];
    puts("Quatre alignes dans le cube. Vous jouez X : niveau ligne colonne, ex. 111 ou 432.");
    for (;;) {
        for (int y = 0; y < 4; y++) {
            for (int z = 0; z < 4; z++) printf("%.4s   ", cases + 16 * z + 4 * y);
            putchar('\n');
        }
        if (aligne('O')) { puts("j'ai gagne"); return 0; }
        if (!libres(64)) { puts("partie nulle"); return 0; }
        int c = -1;
        do {
            if (!demande("coup : ", t, sizeof t)) return 0;
            if (strlen(t) == 3 && strspn(t, "1234") == 3) c = 16 * (t[0] - '1') + 4 * (t[1] - '1') + t[2] - '1';
        } while (c < 0 || cases[c] != '.');
        cases[c] = 'X';
        if (aligne('X')) { puts("vous avez gagne"); return 0; }
        long meilleur = -1;
        int choix = -1;
        for (int i = 0; i < 64; i++)
            if (cases[i] == '.' && interet(i) > meilleur) meilleur = interet(i), choix = i;
        if (choix >= 0) { cases[choix] = 'O'; printf("je joue %d%d%d\n", choix / 16 + 1, choix / 4 % 4 + 1, choix % 4 + 1); }
    }
}

/* --- reversi --- */
typedef struct { char c[64]; } plateau;
static int retourne(plateau *p, int pos, char moi, int faire)
{
    if (p->c[pos] != '.') return 0;
    int n = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int x = pos % 8 + dx, y = pos / 8 + dy, k = 0;
            if (!dx && !dy) continue;
            while (x >= 0 && x < 8 && y >= 0 && y < 8 && p->c[8 * y + x] != '.' && p->c[8 * y + x] != moi) x += dx, y += dy, k++;
            if (!k || x < 0 || x >= 8 || y < 0 || y >= 8 || p->c[8 * y + x] != moi) continue;
            n += k;
            if (faire) for (int i = 1; i <= k; i++) p->c[pos + i * (8 * dy + dx)] = moi;
        }
    if (n && faire) p->c[pos] = moi;
    return n;
}
static int peut(plateau *p, char moi) { for (int i = 0; i < 64; i++) if (retourne(p, i, moi, 0)) return 1; return 0; }
static const signed char poids[8][8] = {
    { 100, -20, 10, 5, 5, 10, -20, 100 }, { -20, -40, -2, -2, -2, -2, -40, -20 }, { 10, -2, 3, 2, 2, 3, -2, 10 }, { 5, -2, 2, 1, 1, 2, -2, 5 },
    { 5, -2, 2, 1, 1, 2, -2, 5 }, { 10, -2, 3, 2, 2, 3, -2, 10 }, { -20, -40, -2, -2, -2, -2, -40, -20 }, { 100, -20, 10, 5, 5, 10, -20, 100 } };
static char autre(char c) { return c == 'X' ? 'O' : 'X'; }
static int cherche_rev(plateau *p, char moi, int prof, int a, int b, int passe)
{
    if (!prof) {
        int s = 0;
        for (int i = 0; i < 64; i++) if (p->c[i] != '.') s += p->c[i] == moi ? poids[i / 8][i % 8] : -poids[i / 8][i % 8];
        return s;
    }
    int joue = 0;
    for (int i = 0; i < 64; i++) {
        plateau q = *p;
        if (!retourne(&q, i, moi, 1)) continue;
        joue = 1;
        int v = -cherche_rev(&q, autre(moi), prof - 1, -b, -a, 0);
        if (v > a) a = v;
        if (a >= b) return a;
    }
    if (joue) return a;
    if (passe) {
        int s = 0;
        for (int i = 0; i < 64; i++) if (p->c[i] != '.') s += p->c[i] == moi ? 1 : -1;
        return s * 1000;
    }
    return -cherche_rev(p, autre(moi), prof - 1, -b, -a, 1);
}
JEU(reversi)
{
    (void)ac; (void)av;
    plateau p;
    memset(p.c, '.', 64);
    p.c[27] = p.c[36] = 'O'; p.c[28] = p.c[35] = 'X';
    char t[64], trait = 'X';
    puts("Vous jouez X. Coups comme d3.");
    for (;;) {
        puts("  a b c d e f g h");
        for (int y = 0; y < 8; y++) {
            printf("%d", y + 1);
            for (int x = 0; x < 8; x++) printf(" %c", p.c[8 * y + x]);
            putchar('\n');
        }
        if (!peut(&p, trait)) {
            trait = autre(trait);
            if (!peut(&p, trait)) break;
            puts("passe");
        }
        int c = -1;
        if (trait == 'X') {
            if (!demande("coup : ", t, sizeof t)) return 0;
            if (t[0] >= 'a' && t[0] <= 'h' && t[1] >= '1' && t[1] <= '8' && !t[2]) c = 8 * (t[1] - '1') + t[0] - 'a';
            if (c < 0 || !retourne(&p, c, 'X', 1)) { puts("coup impossible"); continue; }
        } else {
            int meilleur = -1000000;
            for (int i = 0; i < 64; i++) {
                plateau q = p;
                if (!retourne(&q, i, 'O', 1)) continue;
                int v = -cherche_rev(&q, 'X', 4, -1000000, 1000000, 0);
                if (v > meilleur) meilleur = v, c = i;
            }
            retourne(&p, c, 'O', 1);
            printf("je joue %c%d\n", 'a' + c % 8, c / 8 + 1);
        }
        trait = autre(trait);
    }
    int x = 0, o = 0;
    for (int i = 0; i < 64; i++) x += p.c[i] == 'X', o += p.c[i] == 'O';
    printf("fin de partie : vous %d, moi %d\n", x, o);
    return 0;
}

/* --- dames sur 8x8 : pions x (vous, montent) et o, dames en majuscule ; la prise est obligatoire --- */
struct coup { int n, pas[13]; };
struct liste { int n; struct coup c[64]; };
static int camp(char c) { return c == 'x' || c == 'X' ? 0 : c == 'o' || c == 'O' ? 1 : -1; }
static void prises(plateau p, int pos, int moi, struct coup chemin, struct liste *l)
{
    char piece = p.c[pos];
    int suite = 0;
    for (int d = 0; d < 4; d++) {
        int dx = d & 1 ? 1 : -1, dy = d & 2 ? 1 : -1;
        if (islower((unsigned char)piece) && dy != (moi ? 1 : -1)) continue;
        int x = pos % 8 + 2 * dx, y = pos / 8 + 2 * dy, but = 8 * y + x, milieu = pos + 8 * dy + dx;
        if (x < 0 || x > 7 || y < 0 || y > 7 || p.c[but] != '.' || camp(p.c[milieu]) != !moi || chemin.n >= 12) continue;
        plateau q = p;
        q.c[but] = piece; q.c[pos] = '.'; q.c[milieu] = '.';
        struct coup c = chemin;
        c.pas[c.n++] = but;
        suite = 1;
        /* un pion qui devient dame s'arrete */
        if (islower((unsigned char)piece) && y == (moi ? 7 : 0)) { if (l->n < 64) l->c[l->n++] = c; }
        else prises(q, but, moi, c, l);
    }
    if (!suite && chemin.n > 1 && l->n < 64) l->c[l->n++] = chemin;
}
static void coups_dames(const plateau *p, int moi, struct liste *l)
{
    l->n = 0;
    for (int i = 0; i < 64; i++)
        if (camp(p->c[i]) == moi) prises(*p, i, moi, (struct coup){ 1, { i } }, l);
    if (l->n) return;
    for (int i = 0; i < 64; i++) {
        if (camp(p->c[i]) != moi) continue;
        for (int d = 0; d < 4; d++) {
            int dx = d & 1 ? 1 : -1, dy = d & 2 ? 1 : -1, x = i % 8 + dx, y = i / 8 + dy;
            if (islower((unsigned char)p->c[i]) && dy != (moi ? 1 : -1)) continue;
            if (x >= 0 && x < 8 && y >= 0 && y < 8 && p->c[8 * y + x] == '.' && l->n < 64) l->c[l->n++] = (struct coup){ 2, { i, 8 * y + x } };
        }
    }
}
static void joue_dames(plateau *p, const struct coup *c)
{
    for (int k = 1; k < c->n; k++) {
        int a = c->pas[k - 1], b = c->pas[k];
        p->c[b] = p->c[a]; p->c[a] = '.';
        if (abs(b / 8 - a / 8) == 2) p->c[(a + b) / 2] = '.';
    }
    int fin = c->pas[c->n - 1];
    if (p->c[fin] == 'x' && fin < 8) p->c[fin] = 'X';
    if (p->c[fin] == 'o' && fin >= 56) p->c[fin] = 'O';
}
static int cherche_dames(const plateau *p, int moi, int prof, int a, int b)
{
    struct liste l;
    coups_dames(p, moi, &l);
    if (!l.n) return -10000 - prof;
    if (!prof) {
        int s = 0;
        for (int i = 0; i < 64; i++) {
            int c = camp(p->c[i]);
            if (c < 0) continue;
            int v = isupper((unsigned char)p->c[i]) ? 300 : 100 + 3 * (c ? i / 8 : 7 - i / 8);
            s += c == moi ? v : -v;
        }
        return s;
    }
    for (int i = 0; i < l.n; i++) {
        plateau q = *p;
        joue_dames(&q, &l.c[i]);
        int v = -cherche_dames(&q, !moi, prof - 1, -b, -a);
        if (v > a) a = v;
        if (a >= b) break;
    }
    return a;
}
static void texte_coup(const struct coup *c, char *t)
{
    for (int k = 0; k < c->n; k++) t += sprintf(t, "%s%c%d", k ? "-" : "", 'a' + c->pas[k] % 8, 8 - c->pas[k] / 8);
}
JEU(checkers)
{
    (void)ac; (void)av;
    plateau p;
    for (int i = 0; i < 64; i++) p.c[i] = (i / 8 + i % 8) % 2 == 0 ? '.' : i < 24 ? 'o' : i >= 40 ? 'x' : '.';
    char t[128], nom[64];
    puts("Vous jouez x. Coups comme c3-d4 ; rafle : c3-e5-g7.");
    for (int moi = 0, tours = 0; tours < 200; moi = !moi, tours++) {
        for (int y = 0; y < 8; y++) {
            printf("%d", 8 - y);
            for (int x = 0; x < 8; x++) printf(" %c", p.c[8 * y + x]);
            putchar('\n');
        }
        puts("  a b c d e f g h");
        struct liste l;
        coups_dames(&p, moi, &l);
        if (!l.n) { puts(moi ? "vous avez gagne" : "j'ai gagne"); return 0; }
        int c = -1;
        if (!moi) {
            while (c < 0) {
                if (!demande("coup : ", t, sizeof t)) return 0;
                for (int i = 0; i < l.n; i++) {
                    texte_coup(&l.c[i], nom);
                    if (!strcmp(nom, t)) c = i;
                }
                if (c < 0) {
                    printf("coups possibles :");
                    for (int i = 0; i < l.n; i++) { texte_coup(&l.c[i], nom); printf(" %s", nom); }
                    putchar('\n');
                }
            }
        } else {
            int meilleur = -1000000;
            for (int i = 0; i < l.n; i++) {
                plateau q = p;
                joue_dames(&q, &l.c[i]);
                int v = -cherche_dames(&q, 0, 5, -1000000, 1000000);
                if (v > meilleur) meilleur = v, c = i;
            }
            texte_coup(&l.c[c], nom);
            printf("je joue %s\n", nom);
        }
        joue_dames(&p, &l.c[c]);
    }
    puts("partie nulle");
    return 0;
}

/* --- backgammon ---
   Chaque camp compte ses pointes de son cote : 24 = depart, 1..6 = jan interieur, 25 = barre, 0 = sorti.
   La pointe p d'un camp est la pointe 25-p de l'autre. */
struct bg { int n[2][26]; };
static int permis(const struct bg *b, int j, int de, int d, int *vers)
{
    if (de < 1 || de > 25 || !b->n[j][de] || (b->n[j][25] && de != 25)) return 0;
    int v = de - d;
    if (v < 1) {
        for (int i = 7; i <= 25; i++) if (b->n[j][i]) return 0;
        if (v < 0) for (int i = de + 1; i <= 6; i++) if (b->n[j][i]) return 0;
        v = 0;
    } else if (b->n[!j][25 - v] > 1) return 0;
    *vers = v;
    return 1;
}
static void bouge(struct bg *b, int j, int de, int vers)
{
    b->n[j][de]--;
    b->n[j][vers]++;
    if (vers && b->n[!j][25 - vers] == 1) { b->n[!j][25 - vers] = 0; b->n[!j][25]++; }
}
static int note_bg(const struct bg *b, int j)
{
    int s = 0;
    for (int i = 1; i <= 25; i++) {
        s -= i * b->n[j][i] * 2 - i * b->n[!j][i] * 2;
        if (i <= 24 && b->n[j][i] == 1) s -= 10 + (24 - i) / 2;
        if (i <= 24 && b->n[j][i] >= 2) s += i <= 8 ? 8 : 4;
    }
    return s + 15 * b->n[!j][25] + 20 * b->n[j][0];
}
/* le plus grand nombre de des qu'on peut encore jouer, et la meilleure position atteinte */
struct recherche { int joues, note; struct bg fin; };
static void explore(struct bg b, int j, const int *des, int nd, int faits, struct recherche *r)
{
    int bloque = 1;
    for (int k = 0; k < nd; k++) {
        if (k && des[k] == des[k - 1]) continue;
        int reste[4], m = 0, v;
        for (int i = 0; i < nd; i++) if (i != k) reste[m++] = des[i];
        for (int de = 25; de >= 1; de--) {
            if (!permis(&b, j, de, des[k], &v)) continue;
            bloque = 0;
            struct bg c = b;
            bouge(&c, j, de, v);
            explore(c, j, reste, m, faits + 1, r);
        }
    }
    if (bloque) {
        int n = note_bg(&b, j);
        if (faits > r->joues || (faits == r->joues && n > r->note)) r->joues = faits, r->note = n, r->fin = b;
    }
}
static void montre_bg(const struct bg *b)
{
    printf("vous (x) :");
    for (int i = 25; i >= 0; i--) if (b->n[0][i]) { if (i == 25) printf(" barre:%d", b->n[0][i]); else if (i) printf(" %d:%d", i, b->n[0][i]); else printf(" sortis:%d", b->n[0][i]); }
    printf("\nmoi  (o) :");
    for (int i = 25; i >= 0; i--) if (b->n[1][i]) { if (i == 25) printf(" barre:%d", b->n[1][i]); else if (i) printf(" %d:%d", 25 - i, b->n[1][i]); else printf(" sortis:%d", b->n[1][i]); }
    putchar('\n');
}
JEU(backgammon)
{
    (void)ac; (void)av;
    struct bg b = { { { 0 } } };
    for (int j = 0; j < 2; j++) b.n[j][24] = 2, b.n[j][13] = 5, b.n[j][8] = 3, b.n[j][6] = 5;
    char t[64];
    puts("Vos pions descendent de 24 vers 1. Un de par coup : 13/7, barre/22, 6/sorti. Les pointes affichees sont les votres.");
    for (int j = 0;; j = !j) {
        int d1 = 1 + alea(6), d2 = 1 + alea(6), des[4] = { d1, d2, d1, d1 }, nd = d1 == d2 ? 4 : 2;
        montre_bg(&b);
        printf("%s : des %d %d\n", j ? "moi" : "vous", d1, d2);
        struct recherche r = { -1, 0, b };
        explore(b, j, des, nd, 0, &r);
        if (!r.joues) puts("aucun coup possible");
        else if (j) b = r.fin;
        else {
            for (int restant = r.joues; restant; ) {
                if (!demande("coup : ", t, sizeof t)) return 0;
                char *s = strchr(t, '/');
                if (!s) { puts("ecrire depart/arrivee"); continue; }
                int de = !strncmp(t, "barre", 5) ? 25 : atoi(t), but = !strcmp(s + 1, "sorti") ? 0 : atoi(s + 1), v, ok = 0;
                for (int k = 0; k < nd && !ok; k++) {
                    if (!permis(&b, j, de, des[k], &v) || v != but) continue;
                    /* le coup doit laisser jouer autant de des que possible */
                    int reste[4], m = 0;
                    for (int i = 0; i < nd; i++) if (i != k) reste[m++] = des[i];
                    struct bg c = b;
                    bouge(&c, j, de, v);
                    struct recherche r2 = { -1, 0, c };
                    explore(c, j, reste, m, 0, &r2);
                    if (r2.joues != restant - 1) continue;
                    b = c; nd = m; memcpy(des, reste, sizeof reste); restant--; ok = 1;
                }
                if (!ok) puts("coup impossible");
            }
        }
        if (b.n[j][0] == 15) { montre_bg(&b); puts(j ? "j'ai gagne" : "vous avez gagne"); return 0; }
    }
}
