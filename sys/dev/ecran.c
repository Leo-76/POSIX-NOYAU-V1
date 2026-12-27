/* L'ecran. En demarrage BIOS, le texte VGA en 0xB8000 est affiche par la carte elle-meme. En
   demarrage UEFI il n'y a qu'une image lineaire : le texte est alors garde en memoire et redessine
   ici, case par case, seulement quand il change. */
#include "k.h"
#include "police.h"

#define COLS 80
#define LIGNES 25
volatile u16 *ecran_texte = (volatile u16 *)0xB8000;
static u16 copie[COLS * LIGNES], montre[COLS * LIGNES];
static u8 *image;                       /* 0 : mode texte VGA */
static u32 pas, octets, zoom, marge_x, marge_y;
static int curseur = COLS * LIGNES, curseur_montre = COLS * LIGNES;
static u64 pd_image[512] __attribute__((aligned(PAGE)));
u64 ecran_pdpt_case, ecran_pdpt_valeur;

static const u32 couleurs[16] = { 0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
                                  0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF };

/* les caracteres CP437 hors ASCII dont le systeme se sert : lettre de base et accent */
static const struct { u8 code, base, accent; } accents[] = {
    { 0x82, 'e', '\'' }, { 0x8A, 'e', '`' }, { 0x85, 'a', '`' }, { 0x97, 'u', '`' }, { 0x87, 'c', ',' },
    { 0x90, 'E', '\'' }, { 0x88, 'e', '^' }, { 0x83, 'a', '^' }, { 0x93, 'o', '^' }, { 0x8C, 'i', '^' },
};

/* les traits de cadre : 1 haut, 2 bas, 4 gauche, 8 droite */
static int traits(u8 c)
{
    switch (c) {
    case 0xB3: return 3;   case 0xC4: return 12;  case 0xDA: return 10;  case 0xBF: return 6;
    case 0xC0: return 9;   case 0xD9: return 5;   case 0xC3: return 11;  case 0xB4: return 7;
    case 0xC2: return 14;  case 0xC1: return 13;  case 0xC5: return 15;
    }
    return 0;
}

/* les 16 rangees de 8 points d'un caractere */
static void forme(u8 c, u8 r[16])
{
    memset(r, 0, 16);
    int t = traits(c), accent = 0;
    if (t) {
        for (int y = 0; y < 16; y++) if ((y < 8 && (t & 1)) || (y >= 8 && (t & 2))) r[y] |= 0x10;
        if (t & 4) r[8] |= 0xF0;
        if (t & 8) r[8] |= 0x1F;
        return;
    }
    if (c == 0xDB || c == 0xB0 || c == 0xB1) {
        for (int y = 0; y < 16; y++) r[y] = c == 0xDB ? 0xFF : (y & 1) ? 0xAA : 0x55;
        return;
    }
    for (u32 i = 0; i < sizeof accents / sizeof *accents; i++)
        if (accents[i].code == c) { c = accents[i].base; accent = accents[i].accent; break; }
    if (c == 0) return;
    if (c < 32 || c > 126) c = '?';
    for (int y = 0; y < 7; y++) r[1 + 2 * y] = r[2 + 2 * y] = (u8)(police[c - 32][y] << 1);
    if (accent == ',') r[15] = 0x08;
    else if (accent) {
        r[0] = accent == '\'' ? 0x08 : accent == '`' ? 0x20 : 0x10;
        r[1] = accent == '\'' ? 0x10 : accent == '`' ? 0x10 : 0x28;
    }
}

static void point(u32 x, u32 y, u32 couleur)
{
    u8 *p = image + (u64)(marge_y + y * zoom) * pas + (u64)(marge_x + x * zoom) * octets;
    for (u32 j = 0; j < zoom; j++, p += pas)
        for (u32 i = 0; i < zoom; i++) {
            u8 *q = p + i * octets;
            if (octets == 4) *(volatile u32 *)q = couleur;
            else q[0] = couleur, q[1] = couleur >> 8, q[2] = couleur >> 16;
        }
}

static void dessine_case(int n, u16 v, int avec_curseur)
{
    u8 r[16];
    forme(v & 255, r);
    u32 encre = couleurs[(v >> 8) & 15], fond = couleurs[(v >> 12) & 15];
    for (int y = 0; y < 16; y++) {
        u8 bits = r[y] | (avec_curseur && y >= 14 ? 0xFF : 0);
        for (int x = 0; x < 8; x++) point((n % COLS) * 8 + x, (n / COLS) * 16 + y, bits & (0x80 >> x) ? encre : fond);
    }
}

void ecran_rafraichit(void)
{
    if (!image) return;
    int ancien = curseur_montre, neuf = curseur;
    for (int i = 0; i < COLS * LIGNES; i++) {
        u16 v = copie[i];
        if (v != montre[i] || (ancien != neuf && (i == ancien || i == neuf))) dessine_case(i, montre[i] = v, i == neuf);
    }
    curseur_montre = neuf;
}

/* le curseur : le materiel VGA en mode texte, sinon dessine avec la case */
void ecran_curseur(u16 p)
{
    curseur = p;
    if (!image) { outb(0x3D4, 14); outb(0x3D5, p >> 8); outb(0x3D4, 15); outb(0x3D5, p & 255); }
}

/* l'image decrite par GRUB (Multiboot, drapeau 12) : RVB en 24 ou 32 bits, sous les 4 Go.
   Elle est projetee en supervision a son adresse physique, dans la table du noyau. */
void ecran_init(u32 magie, const u32 *mbi)
{
    if (magie != 0x2BADB002 || !(mbi[0] & (1 << 12))) return;
    const u8 *m = (const u8 *)mbi;
    u64 adresse = *(const u64 *)(m + 88);
    u32 p = *(const u32 *)(m + 96), l = *(const u32 *)(m + 100), h = *(const u32 *)(m + 104);
    u32 bits = m[108], genre = m[109];
    if (genre != 1 || (bits != 32 && bits != 24) || l < 640 || h < 400) return;
    u64 fin = adresse + (u64)p * h, giga = adresse >> 30;
    if (giga == 1 || giga > 3 || (fin - 1) >> 30 != giga) return;   /* le 2e Go est celui des programmes */
    octets = bits / 8; pas = p;
    zoom = l / 640 < h / 400 ? l / 640 : h / 400;
    marge_x = (l - 640 * zoom) / 2; marge_y = (h - 400 * zoom) / 2;
    if (giga) {
        for (u64 a = adresse & ~0x1FFFFFUL; a < fin; a += 0x200000) pd_image[(a >> 21) & 511] = a | 0x9B; /* sans cache */
        ecran_pdpt_case = giga; ecran_pdpt_valeur = (u64)pd_image | 3;
        ((u64 *)pdpt_noyau)[giga] = ecran_pdpt_valeur;
        __asm__ volatile("mov %%cr3,%%rax; mov %%rax,%%cr3" ::: "rax", "memory");
    }
    image = (u8 *)adresse;
    memset(image, 0, (u64)p * h);
    memset(montre, 0xFF, sizeof montre);
    ecran_texte = copie;
}
