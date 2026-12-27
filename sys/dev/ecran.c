/* console sur un tampon d'image : ne redessine que les cellules qui ont change */
#include "ecran.h"
#include "pilote.h"
#include "police.h"

#define CELL_L 8
#define CELL_H 16
#define CELLULES (ECRAN_COLS * ECRAN_LIGNES)

volatile u16 *ecran_texte = (volatile u16 *)0xB8000;
static u16 copie[CELLULES], affiche[CELLULES];
static volatile u8 *image;
static u32 pas, octets, zoom, bord_x, bord_y;
static int curseur_x, curseur_y, curseur_dessine = -1;

/* les 16 couleurs du texte VGA */
static const u32 couleurs[16] = {
    0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
    0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF
};

static void point(u32 x, u32 y, u32 c)
{
    for (u32 j = 0; j < zoom; j++) {
        volatile u8 *p = image + (u64)(bord_y + y * zoom + j) * pas + (u64)(bord_x + x * zoom) * octets;
        for (u32 i = 0; i < zoom; i++, p += octets) {
            if (octets == 4) *(volatile u32 *)p = c;
            else p[0] = c, p[1] = c >> 8, p[2] = c >> 16;
        }
    }
}

/* une rangee de 8 points de la cellule, pour les caracteres de trait et les blocs */
static u8 rangee(u8 c, int y)
{
    if (c == 0xDB) return 0xFF;
    if (c == 0xB1) return y & 1 ? 0xAA : 0x55;
    /* traits : bits haut, bas, gauche, droite */
    static const struct { u8 c, b; } traits[] = {
        { 0xC4, 12 }, { 0xB3, 3 }, { 0xDA, 10 }, { 0xBF, 6 }, { 0xC0, 9 }, { 0xD9, 5 },
        { 0xC3, 11 }, { 0xB4, 7 }, { 0xC2, 14 }, { 0xC1, 13 }, { 0xC5, 15 } };
    for (u32 i = 0; i < sizeof traits / sizeof *traits; i++) if (traits[i].c == c) {
        u8 b = traits[i].b, r = 0;
        if (y == 7) r = (b & 4 ? 0xF0 : 0) | (b & 8 ? 0x1F : 0);
        if ((b & 1 && y <= 7) || (b & 2 && y >= 7)) r |= 0x10;
        return r;
    }
    return (u8)(police[c][y / 2] << 1);          /* 5 points au milieu de la cellule, rangees doublees */
}

static void cellule(int n, u16 v, int curseur)
{
    u32 encre = couleurs[v >> 8 & 15], fond = couleurs[v >> 12 & 7];
    u32 x0 = n % ECRAN_COLS * CELL_L, y0 = n / ECRAN_COLS * CELL_H;
    for (int y = 0; y < CELL_H; y++) {
        u8 r = curseur && y >= CELL_H - 2 ? 0xFF : rangee((u8)v, y);
        for (int x = 0; x < CELL_L; x++) point(x0 + x, y0 + y, r & 0x80 >> x ? encre : fond);
    }
}

void ecran_rafraichit(void)
{
    if (!image) return;
    int cur_ = curseur_y * ECRAN_COLS + curseur_x;
    for (int n = 0; n < CELLULES; n++) {
        u16 v = copie[n];
        if (v == affiche[n] && n != curseur_dessine && n != cur_) continue;
        if (v == affiche[n] && n == cur_ && n == curseur_dessine) continue;
        cellule(n, v, n == cur_);
        affiche[n] = v;
    }
    curseur_dessine = cur_;
}

void ecran_curseur(int x, int y)
{
    curseur_x = x;
    curseur_y = y;
}

void ecran_graphique(u64 adresse, u32 pas_, u32 largeur, u32 hauteur, u32 bits)
{
    if ((bits != 32 && bits != 24) || largeur < ECRAN_COLS * CELL_L || hauteur < ECRAN_LIGNES * CELL_H) return;
    volatile u8 *p = mmio(adresse, (u64)pas_ * hauteur);
    if (!p) return;
    image = p; pas = pas_; octets = bits / 8;
    u32 zx = largeur / (ECRAN_COLS * CELL_L), zy = hauteur / (ECRAN_LIGNES * CELL_H);
    zoom = zx < zy ? zx : zy;
    bord_x = (largeur - ECRAN_COLS * CELL_L * zoom) / 2;
    bord_y = (hauteur - ECRAN_LIGNES * CELL_H * zoom) / 2;
    for (u32 y = 0; y < hauteur; y++) for (u32 x = 0; x < largeur * octets; x++) image[(u64)y * pas + x] = 0;
    for (int n = 0; n < CELLULES; n++) copie[n] = affiche[n] = 0x0720;
    ecran_texte = copie;
}
