/* Menu de demarrage dessine en mode texte VGA (demande par le mot "menu" sur la ligne de commande
   Multiboot). Les interruptions sont encore coupees : clavier et port serie sont lus par scrutation. */
#include "k.h"
#define COM 0x3F8
#define CHOIX 5
#define vga ecran_texte

static void texte(int x, int y, const char *s, u8 a) { while (*s) vga[y * 80 + x++] = (u16)(a << 8) | (u8)*s++; }
static void efface(void) { for (int i = 0; i < 80 * 25; i++) vga[i] = 0x0720; }
static void curseur(u16 p) { ecran_curseur(p); }

/* codes CP437 : \x82 e aigu, \x8a e grave, \x85 a grave */
static const char *const noms[CHOIX] = {
    "1. D\x82marrer avec sh", "2. D\x82marrer avec psh", "3. D\x82marrage d\x82taill\x82 (messages du noyau)", "4. Journal du noyau sur le port s\x82rie",
    "5. Red\x82marrer l'ordinateur"
};
static void cadre_(void)
{
    for (int x = 13; x < 67; x++) vga[2 * 80 + x] = vga[4 * 80 + x] = vga[17 * 80 + x] = 0x07C4;
    for (int y = 3; y < 17; y++) vga[y * 80 + 13] = vga[y * 80 + 66] = 0x07B3;
    vga[2 * 80 + 13] = 0x07DA; vga[2 * 80 + 66] = 0x07BF; vga[17 * 80 + 13] = 0x07C0; vga[17 * 80 + 66] = 0x07D9;
    vga[4 * 80 + 13] = 0x07C3; vga[4 * 80 + 66] = 0x07B4;
}
static void dessine(int sel, int reste, int pause)
{
    efface(); cadre_();
    texte(15, 3, "Menu de d\x82marrage : shell POSIX sur POSIX-NOYAU", 0x0F);
    for (int i = 0; i < CHOIX; i++) {
        u8 a = i == sel ? 0x70 : 0x07;
        if (i == sel) for (int x = 14; x < 66; x++) vga[(6 + i) * 80 + x] = 0x7020;
        texte(15, 6 + i, noms[i], a);
    }
    if (!sel) texte(41, 6, "[Entr\x82" "e]", 0x70);
    texte(15, 12, "Noyau : POSIX-NOYAU x86_64 (1 sur 1)", 0x07);
    texte(15, 13, "Options : 1 processeur, syst\x8ame en m\x82moire", 0x07);
    if (pause) texte(13, 20, "En pause. [Espace] pour continuer.", 0x0B);
    else {
        char n[] = "D\x82marrage automatique dans 00 s. [Espace] pour mettre en pause";
        n[27] = reste >= 10 ? '0' + reste / 10 : ' '; n[28] = '0' + reste % 10;
        texte(13, 20, n, 0x0B);
    }
    texte(13, 21, "Touches : 1 \x85 5, fl\x8a" "ches haut/bas, [Entr\x82" "e]", 0x07);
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
/* rend le rang choisi : 0 sh, 1 psh, 2 detaille, 3 journal sur le port serie, 4 redemarrer */
int menu_demarrage(void)
{
    int serie = inb(COM + 5) != 0xFF, sel = 0, reste = 10, pause = 0;
    time_t avant = horloge_rtc();
    curseur(80 * 25);
    dessine(sel, reste, pause);
    for (;;) {
        ecran_rafraichit();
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
    efface(); curseur(0); ecran_rafraichit();
    return sel;
}
