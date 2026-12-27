#define COM 0x3F8
#define TAILLE 1024
#define FIN 0x100                       /* marque Ctrl-D dans le tampon */
#define SORTIE 4096
#define NPTY 8
struct tty {
    struct termios tio;
    u16 pret[TAILLE]; u32 lu, ecrit;            /* entree prete a etre lue */
    char ligne[256]; u32 nl;                    /* ligne en cours de frappe */
    int fg, session, suspendu;
    u64 dernier_octet;
    struct winsize taille;
    /* pseudo-terminal : ce que lit le cote maitre */
    int maitre, verrou, ouverts, deja_ouvert;
    u8 sortie[SORTIE]; u32 slu, secr;
};
static struct tty ttys[1 + NPTY];               /* 0 : la console */
#define CONSOLE (&ttys[0])
#define EST(t, c, i) ((c) && (c) == (t)->tio.c_cc[i])       /* 0 = _POSIX_VDISABLE */

/* Ecran VGA : assez des suites de commande VT100/ANSI pour un editeur plein ecran */
#define LIGNES 25
#define COLS 80
#define vga ecran_texte
static int cx, cy, etat, np, prive, haut, bas = LIGNES - 1, sx, sy, gras, inverse, souligne, encre = 7, fond;
static int par[8];
static u8 taquets[COLS];
static int graphique;
static u8 trait(u8 c)
{
    static const char de[] = "`afgjklmnoqstuvwx~+,-.0h";
    static const u8 vers[] = { 4, 0xB1, 0xF8, 0xF1, 0xD9, 0xBF, 0xDA, 0xC0, 0xC5, 0xC4, 0xC4, 0x5F, 0xC3, 0xB4, 0xC1, 0xC2, 0xB3, 0xFA, 26, 27, 24, 25, 0xDB, 0xB0 };
    for (int i = 0; de[i]; i++) if (de[i] == c) return vers[i];
    return c;
}
static u16 blanc(void) { return (fond << 12) | (encre << 8) | ' '; }
static void vide(int de, int a) { for (int i = de; i < a; i++) vga[i] = blanc(); }
/* decale les lignes de..bas de n vers le haut (n > 0) ou vers le bas */
static void defile(int de, int n)
{
    int h = bas - de + 1;
    if (n > h) n = h;
    if (n < -h) n = -h;
    if (n > 0) {
        for (int i = de * COLS; i < (bas + 1 - n) * COLS; i++) vga[i] = vga[i + n * COLS];
        vide((bas + 1 - n) * COLS, (bas + 1) * COLS);
    } else if (n < 0) {
        for (int i = (bas + 1) * COLS - 1; i >= (de - n) * COLS; i--) vga[i] = vga[i + n * COLS];
        vide(de * COLS, (de - n) * COLS);
    }
}
static void curseur(void)
{
    u16 p = cy * COLS + (cx < COLS ? cx : COLS - 1);
    ecran_curseur(cx < COLS ? cx : COLS - 1, cy);
    outb(0x3D4, 14); outb(0x3D5, p >> 8); outb(0x3D4, 15); outb(0x3D5, p & 255);
}
static void descend(void) { if (cy == bas) defile(haut, 1); else if (cy < LIGNES - 1) cy++; }
static int borne(int v, int max) { return v < 0 ? 0 : v > max ? max : v; }
static void vga_raz(void)
{
    haut = 0; bas = LIGNES - 1; gras = inverse = souligne = fond = graphique = 0; encre = 7; cx = cy = etat = 0;
    for (int i = 0; i < COLS; i++) taquets[i] = i && !(i % 8);
    vide(0, COLS * LIGNES);
}
static void attributs(void)
{
    static const u8 couleur[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };     /* ordre ANSI -> ordre VGA */
    for (int i = 0; i < (np ? np : 1); i++) {
        int v = par[i];
        if (!v) gras = inverse = souligne = fond = 0, encre = 7;
        else if (v == 1) gras = 1;
        else if (v == 4) souligne = 1;
        else if (v == 7) inverse = 1;
        else if (v == 22) gras = 0;
        else if (v == 24) souligne = 0;
        else if (v == 27) inverse = 0;
        else if (v >= 30 && v <= 37) encre = couleur[v - 30];
        else if (v == 39) encre = 7;
        else if (v >= 40 && v <= 47) fond = couleur[v - 40];
        else if (v == 49) fond = 0;
    }
}
static void commande(u8 c)
{
    int n = par[0] ? par[0] : 1, pos = cy * COLS + (cx < COLS ? cx : COLS - 1), fin = (cy + 1) * COLS;
    if (n > 2000) n = 2000;
    if (prive) return;                                   /* ?25h, ?1049h... sans effet */
    switch (c) {
    case 'A': cy = borne(cy - n, LIGNES - 1); break;
    case 'B': cy = borne(cy + n, LIGNES - 1); break;
    case 'C': cx = borne(cx + n, COLS - 1); break;
    case 'D': cx = borne(cx - n, COLS - 1); break;
    case 'G': cx = borne(n - 1, COLS - 1); break;
    case 'd': cy = borne(n - 1, LIGNES - 1); break;
    case 'H': case 'f': cy = borne(n - 1, LIGNES - 1); cx = borne((par[1] ? par[1] : 1) - 1, COLS - 1); break;
    case 'J': if (par[0] == 0) vide(pos, COLS * LIGNES); else if (par[0] == 1) vide(0, pos + 1); else vide(0, COLS * LIGNES); break;
    case 'K': if (par[0] == 0) vide(pos, fin); else if (par[0] == 1) vide(cy * COLS, pos + 1); else vide(cy * COLS, fin); break;
    case 'L': if (cy >= haut && cy <= bas) defile(cy, -n); break;
    case 'M': if (cy >= haut && cy <= bas) defile(cy, n); break;
    case 'P': if (n > fin - pos) n = fin - pos; for (int i = pos; i < fin - n; i++) vga[i] = vga[i + n]; vide(fin - n, fin); break;
    case '@': if (n > fin - pos) n = fin - pos; for (int i = fin - 1; i >= pos + n; i--) vga[i] = vga[i - n]; vide(pos, pos + n); break;
    case 'S': defile(haut, n); break;
    case 'T': defile(haut, -n); break;
    case 'g': if (par[0] == 3) memset(taquets, 0, sizeof taquets); else if (cx < COLS) taquets[cx] = 0; break;
    case 'm': attributs(); break;
    case 'r': {
        int h = (par[0] ? par[0] : 1) - 1, b = (par[1] ? par[1] : LIGNES) - 1;
        if (h >= 0 && b < LIGNES && h < b) haut = h, bas = b, cx = cy = 0;
        break;
    }
    case 's': sx = cx; sy = cy; break;
    case 'u': cx = sx; cy = sy; break;
    }
}
