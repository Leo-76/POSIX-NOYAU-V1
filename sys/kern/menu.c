/* Menu de demarrage dessine en mode texte VGA (demande par le mot "menu" sur la ligne de commande
   Multiboot). Les interruptions sont encore coupees : clavier et port serie sont lus par scrutation. */
#include "k.h"
#define COM 0x3F8
#define CHOIX 4
#include "../dev/ecran.h"
#define vga ecran_texte

static void texte(int x, int y, const char *s, u8 a) { while (*s) vga[y * 80 + x++] = (u16)(a << 8) | (u8)*s++; }
static void efface(void) { for (int i = 0; i < 80 * 25; i++) vga[i] = 0x0720; }
static void curseur(u16 p) { ecran_curseur(p % 80, p / 80 % 25); outb(0x3D4, 14); outb(0x3D5, p >> 8); outb(0x3D4, 15); outb(0x3D5, p & 255); }

/* codes CP437 : \x82 e aigu, \x8a e grave */
static const char *const noms[CHOIX] = {
    "1. D\x82marrer le shell POSIX", "2. D\x82marrer en clavier QWERTY", "3. Red\x82marrer", "4. \x90teindre"
};
static void cadre_(void)
{
    for (int x = 13; x < 66; x++) vga[3 * 80 + x] = vga[20 * 80 + x] = 0x07C4, vga[5 * 80 + x] = 0x07C4;
    for (int y = 4; y < 20; y++) vga[y * 80 + 13] = vga[y * 80 + 66] = 0x07B3;
    vga[3 * 80 + 13] = 0x07DA; vga[3 * 80 + 66] = 0x07BF; vga[20 * 80 + 13] = 0x07C0; vga[20 * 80 + 66] = 0x07D9;
}
static void dessine(int sel, int reste, int pause)
{
    efface(); cadre_();
    texte(16, 4, "Chargeur de d\x82marrage POSIX-NOYAU : shell", 0x07);
    for (int i = 0; i < CHOIX; i++) {
        u8 a = i == sel ? 0x70 : 0x07;
        if (i == sel) for (int x = 16; x < 58; x++) vga[(7 + i) * 80 + x] = 0x7020;
        texte(16, 7 + i, noms[i], a);
        if (i == sel) texte(50, 7 + i, "[Entr\x82" "e]", a);
    }
    texte(16, 12, "Noyau : POSIX-NOYAU x86_64", 0x07);
    texte(16, 14, "Fl\x8a" "ches ou chiffre pour choisir,", 0x07);
    texte(16, 15, "[Entr\x82" "e] pour d\x82marrer.", 0x07);
    if (pause) texte(8, 22, "En pause. [Espace] pour continuer, [Entr\x82" "e] pour d\x82marrer.", 0x07);
    else {
        char n[] = "D\x82marrage dans 00 s. [Espace] pour mettre en pause.";
        n[15] = reste >= 10 ? '0' + reste / 10 : ' '; n[16] = '0' + reste % 10;
        texte(14, 22, n, 0x07);
    }
    ecran_rafraichit();
}
enum { RIEN, HAUT = 256, BAS, ENTREE, ESPACE };
static int touche(int serie)
{
    static int esc;
    if (inb(0x64) & 1) {
        u8 s = inb(0x60);
        if (s == 0xE0) return RIEN;
        if (s & 0x80) return RIEN;
        if (s == 0x48) return HAUT;
        if (s == 0x50) return BAS;
        if (s == 0x1C) return ENTREE;
        if (s == 0x39) return ESPACE;
        if (s >= 2 && s < 2 + CHOIX) return '1' + s - 2;
    }
    if (serie && (inb(COM + 5) & 1)) {
        u8 c = inb(COM);
        if (c == 27) { esc = 1; return RIEN; }
        if (esc) { if (c == '[') return RIEN; esc = 0; return c == 'A' ? HAUT : c == 'B' ? BAS : RIEN; }
        if (c == '\r' || c == '\n') return ENTREE;
        if (c == ' ') return ESPACE;
        if (c >= '1' && c < '1' + CHOIX) return c;
    }
    return RIEN;
}
/* rend le rang choisi : 0 AZERTY, 1 QWERTY, 2 redemarrer, 3 eteindre */
int menu_demarrage(void)
{
    int serie = inb(COM + 5) != 0xFF, sel = 0, reste = 10, pause = 0;
    time_t avant = horloge_rtc();
    curseur(80 * 25);
    dessine(sel, reste, pause);
    for (;;) {
        int t = touche(serie);
        time_t la = horloge_rtc();
        if (t == ENTREE) break;
        if (t != RIEN) {
            if (t == HAUT) sel = (sel + CHOIX - 1) % CHOIX, pause = 1;
            else if (t == BAS) sel = (sel + 1) % CHOIX, pause = 1;
            else if (t == ESPACE) pause = !pause;
            else sel = t - '1', pause = 1;
            dessine(sel, reste, pause);
        } else if (la != avant) {
            avant = la;
            if (!pause) { if (--reste <= 0) break; dessine(sel, reste, pause); }
        }
    }
    efface(); curseur(0);
    return sel;
}
