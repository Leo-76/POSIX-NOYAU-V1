/* Terminaux : la console (liaison serie + ecran VGA + clavier PS/2) et les pseudo-terminaux,
   avec la meme discipline de ligne termios */
#include "k.h"
#include "claviers.h"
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
static volatile u16 *const vga = (volatile u16 *)0xB8000;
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
static void vga_putc(u8 c)
{
    if (etat == 1) {                                     /* apres ESC */
        etat = 0;
        if (c == '[') { etat = 2; np = prive = 0; memset(par, 0, sizeof par); return; }
        if (c == '(' || c == ')') { etat = c == '(' ? 3 : 4; return; }
        if (c == 'D') descend();
        else if (c == 'E') cx = 0, descend();
        else if (c == 'M') { if (cy == haut) defile(haut, -1); else if (cy) cy--; }
        else if (c == 'H') { if (cx < COLS) taquets[cx] = 1; }
        else if (c == '7') sx = cx, sy = cy;
        else if (c == '8') cx = sx, cy = sy;
        else if (c == 'c') vga_raz();
        curseur();
        return;
    }
    if (etat == 2) {
        if (c >= '0' && c <= '9') { if (!np) np = 1; if (np <= 8 && par[np - 1] < 10000) par[np - 1] = par[np - 1] * 10 + c - '0'; }
        else if (c == ';') { if (!np) np = 1; if (np < 8) np++; }
        else if (c == '?' || c == '>' || c == '=') prive = 1;
        else if (c >= '@' && c <= '~') { commande(c); etat = 0; curseur(); }
        else if (c == 27) etat = 1;
        return;
    }
    if (etat == 3 || etat == 4) { if (etat == 3) graphique = c == '0'; etat = 0; return; }
    if (c == 27) { etat = 1; return; }
    if (c == '\n') descend();
    else if (c == '\r') cx = 0;
    else if (c == '\b') { if (cx >= COLS) cx = COLS - 2; else if (cx) cx--; else if (cy) cy--, cx = COLS - 1; }
    else if (c == '\t') { do cx++; while (cx < COLS - 1 && !taquets[cx]); if (cx >= COLS) cx = COLS - 1; }
    else if (c >= 32 && c != 127) {
        if (cx >= COLS) cx = 0, descend();               /* le passage a la ligne attend le caractere suivant */
        int e = encre | (gras ? 8 : 0) | (souligne ? 9 : 0), f = fond;
        if (inverse) { int t = e & 7; e = f; f = t; }
        vga[cy * COLS + cx++] = (f << 12) | (e << 8) | (graphique ? trait(c) : c);
    }
    curseur();
}
/* Port serie absent (pas de COM1 : Parallels, VirtualBox, PC) : toute lecture rend 0xFF, "octet recu" compris */
static int serie;
static void serie_putc(u8 c)
{
    if (!serie) return;
    for (int i = 0; i < 100000 && !(inb(COM + 5) & 0x20); i++) { }
    outb(COM, c);
}
void console_putc(char c)
{
    if (c == '\n') { serie_putc('\r'); vga_putc('\r'); }
    serie_putc(c); vga_putc(c);
}
static void tty_neuf(struct tty *t)
{
    memset(t, 0, sizeof *t);
    t->tio.c_iflag = ICRNL; t->tio.c_oflag = OPOST; t->tio.c_lflag = ISIG | ICANON | ECHO | ECHOE;
    t->tio.c_cc[VINTR] = 3; t->tio.c_cc[VQUIT] = 28; t->tio.c_cc[VERASE] = 127; t->tio.c_cc[VKILL] = 21;
    t->tio.c_cc[VEOF] = 4; t->tio.c_cc[VSUSP] = 26; t->tio.c_cc[VMIN] = 1; t->tio.c_cc[VSTART] = 17; t->tio.c_cc[VSTOP] = 19;
    t->tio.c_cflag = CS8 | CREAD | CLOCAL; t->tio.c_lflag |= ECHOK; t->tio.c_ispeed = t->tio.c_ospeed = 115200;
    t->taille = (struct winsize){ 25, 80, 0, 0 };
}
void tty_init(void)
{
    outb(COM + 1, 0); outb(COM + 3, 0x80); outb(COM, 1); outb(COM + 1, 0);
    outb(COM + 3, 3); outb(COM + 2, 0xC7); outb(COM + 4, 0x0B); outb(COM + 1, 1);
    serie = inb(COM + 5) != 0xFF;
    vga_raz();
    tty_neuf(CONSOLE);
}
static void pousse(struct tty *t, u16 c) { if (t->ecrit - t->lu < TAILLE) t->pret[t->ecrit++ % TAILLE] = c; }
static u32 place_sortie(struct tty *t) { return SORTIE - (t->secr - t->slu); }
static void pousse_sortie(struct tty *t, u8 c) { if (place_sortie(t)) t->sortie[t->secr++ % SORTIE] = c; }
/* un octet emis vers le terminal : ecran et serie, ou tampon lu par le maitre */
static void emet(struct tty *t, u8 c)
{
    if (t == CONSOLE) { console_putc(c); return; }
    if (c == '\n' && (t->tio.c_oflag & OPOST) && (t->tio.c_oflag & ONLCR)) pousse_sortie(t, '\r');
    pousse_sortie(t, c);
    reveiller(t->sortie);
}
static void echo(struct tty *t, u8 c)
{
    if (!(t->tio.c_lflag & ECHO) && !(c == '\n' && (t->tio.c_lflag & ECHONL) && (t->tio.c_lflag & ICANON))) return;
    if (c < 32 && c != '\n' && c != '\t') { emet(t, '^'); emet(t, c + 64); }
    else emet(t, c);
}
static void efface_un(struct tty *t)
{
    t->nl--;
    if ((t->tio.c_lflag & ECHO) && (t->tio.c_lflag & ECHOE)) { emet(t, '\b'); emet(t, ' '); emet(t, '\b'); }
}
static void recoit(struct tty *t, u8 c)
{
    if (t->tio.c_iflag & ISTRIP) c &= 0x7f;
    if (c == '\r') { if (t->tio.c_iflag & IGNCR) return; if (t->tio.c_iflag & ICRNL) c = '\n'; }
    else if (c == '\n' && (t->tio.c_iflag & INLCR)) c = '\r';
    if (t->tio.c_iflag & IXON) {
        if (c && c == t->tio.c_cc[VSTOP]) { t->suspendu = 1; return; }
        if (c && c == t->tio.c_cc[VSTART]) { t->suspendu = 0; reveiller(&t->suspendu); return; }
    }
    if (t->tio.c_lflag & ISIG) {
        int s = EST(t, c, VINTR) ? SIGINT : EST(t, c, VQUIT) ? SIGQUIT : EST(t, c, VSUSP) ? SIGTSTP : 0;
        if (s) { if (!(t->tio.c_lflag & NOFLSH)) t->nl = 0, t->lu = t->ecrit; echo(t, c); echo(t, '\n'); if (t->fg) signal_groupe(t->fg, s); return; }
    }
    if (!(t->tio.c_lflag & ICANON)) { pousse(t, c); echo(t, c); t->dernier_octet = tics; reveiller(t->pret); return; }
    if (EST(t, c, VERASE) || c == '\b') { if (t->nl) efface_un(t); return; }
    if (EST(t, c, VKILL)) { while (t->nl) efface_un(t); return; }
    if (EST(t, c, VEOF)) {
        for (u32 i = 0; i < t->nl; i++) pousse(t, (u8)t->ligne[i]);
        if (!t->nl) pousse(t, FIN);
        t->nl = 0; reveiller(t->pret); return;
    }
    echo(t, c);
    if (c == '\n' || EST(t, c, VEOL)) {
        for (u32 i = 0; i < t->nl; i++) pousse(t, (u8)t->ligne[i]);
        pousse(t, c); t->nl = 0; reveiller(t->pret);
    } else if (t->nl < sizeof t->ligne) t->ligne[t->nl++] = c;
}
void tty_recoit(u8 c) { recoit(CONSOLE, c); }
void serie_irq(void) { while (serie && (inb(COM + 5) & 1)) tty_recoit(inb(COM)); }

static int azerty = 1;
void clavier_qwerty(void) { azerty = 0; }
static void touche(u8 sc)
{
    static int maj, ctrl, e0, altgr, caps;
    if (sc == 0xE0) { e0 = 1; return; }
    int rel = sc & 0x80; sc &= 0x7F;
    int etendu = e0; e0 = 0;
    if (sc == 0x38) { altgr = !rel; return; }
    if (sc == 0x1D) { ctrl = !rel; return; }
    if (etendu) {                               /* fleches : memes suites qu'un terminal VT100 */
        int f = sc == 0x48 ? 'A' : sc == 0x50 ? 'B' : sc == 0x4D ? 'C' : sc == 0x4B ? 'D' : sc == 0x47 ? 'H' : sc == 0x4F ? 'F' : 0;
        int g = sc == 0x52 ? '2' : sc == 0x53 ? '3' : sc == 0x49 ? '5' : sc == 0x51 ? '6' : 0;     /* inser, suppr, page */
        if ((f || g) && !rel) { tty_recoit(27); tty_recoit('['); tty_recoit(f ? f : g); if (g) tty_recoit('~'); }
        return;
    }
    if (sc == 0x2A || sc == 0x36) { maj = !rel; return; }
    if (rel) return;
    if (sc == 0x3A) { caps = !caps; return; }
    if (sc == 0x57) { azerty = 1; kprintf("\n[clavier AZERTY]\n"); return; }
    if (sc == 0x58) { azerty = 0; kprintf("\n[clavier QWERTY]\n"); return; }
    if (sc >= 0x3B && sc <= 0x44) {          /* F1 a F10, comme un xterm (F11 et F12 : disposition) */
        static const char *const f[] = { "OP", "OQ", "OR", "OS", "[15~", "[17~", "[18~", "[19~", "[20~", "[21~" };
        tty_recoit(27);
        for (const char *p = f[sc - 0x3B]; *p; p++) tty_recoit(*p);
        return;
    }
    if (sc > 0x56) return;
    u8 c;
    if (altgr && azerty) c = kb_az_a[sc];
    else {
        u8 min = azerty ? kb_az_n[sc] : kb_us_n[sc];
        int m = maj ^ (caps && min >= 'a' && min <= 'z');
        c = azerty ? (m ? kb_az_m[sc] : kb_az_n[sc]) : (m ? kb_us_m[sc] : kb_us_n[sc]);
    }
    if (!c) return;
    if (c == 8) c = 127;
    if (ctrl) c &= 31;
    tty_recoit(c);
}
void clavier_irq(void) { while (inb(0x64) & 1) touche(inb(0x60)); }

/* un processus en arriere-plan qui utilise son terminal est arrete */
static int arriere_plan(struct tty *t, int sig)
{
    if (cur->sid != t->session || cur->pgid == t->fg) return 0;
    if ((moi->bloques & BIT(sig)) || cur->act[sig].sa_handler == SIG_IGN) return sig == SIGTTIN ? -EIO : 0;
    if (groupe_orphelin(cur->pgid, NULL)) return -EIO;
    signal_groupe(cur->pgid, sig);
    return -ERESTART;
}
static u32 copie(struct tty *t, u64 buf, u64 i, u64 n)
{
    while (i < n && t->lu != t->ecrit) {
        u16 c = t->pret[t->lu % TAILLE];
        if (c == FIN) { if (!i) t->lu++; break; }
        t->lu++;
        ((char *)buf)[i++] = (char)c;
        if ((t->tio.c_lflag & ICANON) && (c == '\n' || EST(t, c, VEOL))) break;
    }
    reveiller(&t->lu);                  /* de la place pour le maitre */
    return (u32)i;
}
/* reveil periodique des lectures temporisees */
void tty_minuteur(void) { for (int i = 0; i <= NPTY; i++) reveiller(ttys[i].pret); }

/* le terminal de controle de la session ; faute d'en avoir un, la console */
static struct tty *controle(void)
{
    for (int i = 1; i <= NPTY; i++) if (ttys[i].maitre && ttys[i].session == cur->sid) return &ttys[i];
    return CONSOLE;
}
/* le terminal designe par un numero de peripherique ; *cote_maitre : le maitre d'un pseudo-terminal */
struct tty *tty_de(u32 rdev, int *cote_maitre)
{
    int m = rdev >= RDEV_MAITRE && rdev < RDEV_MAITRE + NPTY;
    if (cote_maitre) *cote_maitre = m;
    if (rdev == RDEV_CONSOLE) return CONSOLE;
    if (rdev == RDEV_TTY) return controle();
    if (m) return &ttys[1 + rdev - RDEV_MAITRE];
    if (rdev >= RDEV_ESCLAVE && rdev < RDEV_ESCLAVE + NPTY) return &ttys[1 + rdev - RDEV_ESCLAVE];
    return NULL;
}

/* ---------- pseudo-terminaux ---------- */
static void nom_esclave(char *d, int n) { strlcpy(d, "/dev/pts/0", 16); d[9] = (char)('0' + n); }
static void esclave_rend(int n, u32 uid, u32 gid, u32 mode)
{
    char nom[16]; struct inode *ip;
    nom_esclave(nom, n);
    if (!namei(nom, &ip)) ip->uid = uid, ip->gid = gid, ip->mode = S_IFCHR | mode, ip->ctime = maintenant();
}
/* ouverture de /dev/ptmx : le fichier recoit un inode sans nom qui designe le maitre */
int pty_ouvre_maitre(struct file *f)
{
    int n = 0;
    while (n < NPTY && (ttys[1 + n].maitre || ttys[1 + n].ouverts)) n++;
    if (n == NPTY) return -ENOSPC;
    struct inode *ip = ialloc(S_IFCHR | 0600, 0);
    if (!ip) return -ENFILE;
    struct tty *t = &ttys[1 + n];
    tty_neuf(t);
    t->tio.c_oflag = OPOST | ONLCR;
    t->maitre = t->verrou = 1;
    ip->rdev = RDEV_MAITRE + n; ip->nlink = 0;
    iput(f->ip); f->ip = iget(ip);
    esclave_rend(n, cur->uid, cur->egid, 0620);
    return 0;
}
/* ouverture d'un terminal : le cote esclave doit avoir son maitre et etre deverrouille */
int tty_ouvre(struct file *f, int drapeaux)
{
    u32 rdev = f->ip->rdev;
    if (rdev < RDEV_ESCLAVE || rdev >= RDEV_ESCLAVE + NPTY) return 0;
    struct tty *t = &ttys[1 + rdev - RDEV_ESCLAVE];
    if (!t->maitre || t->verrou) return -EIO;
    t->ouverts++; t->deja_ouvert = 1; f->tty = (int)(rdev - RDEV_ESCLAVE) + 1;
    /* un chef de session sans terminal prend celui-ci, sauf O_NOCTTY */
    if (!(drapeaux & O_NOCTTY) && cur->sid == cur->pid && !t->session && controle() == CONSOLE && CONSOLE->session != cur->sid)
        t->session = cur->sid, t->fg = cur->pgid;
    return 0;
}
/* dernier descripteur ferme : raccrochage (maitre) ou un esclave de moins */
void tty_ferme(struct file *f)
{
    if (f->tty) {
        struct tty *t = &ttys[f->tty];
        if (!--t->ouverts) reveiller(t->sortie);
        return;
    }
    if (!f->ip || !S_ISCHR(f->ip->mode) || f->ip->rdev < RDEV_MAITRE || f->ip->rdev >= RDEV_MAITRE + NPTY) return;
    int n = (int)(f->ip->rdev - RDEV_MAITRE);
    struct tty *t = &ttys[1 + n];
    if (t->fg) { signal_groupe(t->fg, SIGHUP); signal_groupe(t->fg, SIGCONT); }
    t->maitre = t->session = t->fg = t->suspendu = 0;
    t->lu = t->ecrit; t->nl = 0;
    reveiller(t->pret); reveiller(t->sortie); reveiller(&t->suspendu);
    esclave_rend(n, 0, 0, 0600);
}

/* pour select et poll */
int tty_pret(u32 rdev, int ecriture)
{
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return 1;
    if (m) return ecriture ? t->ecrit - t->lu < TAILLE - 260 : t->slu != t->secr || (t->deja_ouvert && !t->ouverts);
    if (ecriture) return t == CONSOLE || !t->maitre || place_sortie(t) >= 2;
    return t->lu != t->ecrit || (t != CONSOLE && !t->maitre);
}

static long maitre_lit(struct tty *t, u64 buf, u64 n, int nonblock)
{
    if (!n) return 0;
    while (t->slu == t->secr) {
        if (t->deja_ouvert && !t->ouverts) return 0;
        if (nonblock) return -EAGAIN;
        if (dormir(t->sortie)) return -ERESTART;
    }
    u64 i = 0;
    while (i < n && t->slu != t->secr) ((char *)buf)[i++] = (char)t->sortie[t->slu++ % SORTIE];
    reveiller(t->sortie);               /* de la place pour l'esclave */
    return (long)i;
}
static long maitre_ecrit(struct tty *t, u64 buf, u64 n, int nonblock)
{
    for (u64 i = 0; i < n; i++) {
        while (t->ecrit - t->lu >= TAILLE - 260) {
            if (nonblock) return i ? (long)i : -EAGAIN;
            if (dormir(&t->lu)) return i ? (long)i : -ERESTART;
        }
        recoit(t, ((const u8 *)buf)[i]);
    }
    return (long)n;
}

long tty_lit(u32 rdev, u64 buf, u64 n, int nonblock)
{
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return -ENXIO;
    if (m) return maitre_lit(t, buf, n, nonblock);
    if (t != CONSOLE && !t->maitre) return 0;
    int r = arriere_plan(t, SIGTTIN);
    if (r) return r;
    if (!n) return 0;
    int canon = t->tio.c_lflag & ICANON;
    u64 min = canon ? 1 : t->tio.c_cc[VMIN], delai = canon ? 0 : t->tio.c_cc[VTIME] * (HZ / 10);
    if (min > n) min = n;
    u64 debut = tics, i = 0;
    for (;;) {
        int avait = t->lu != t->ecrit;
        i = copie(t, buf, i, n);
        if (canon ? avait : (min ? i >= min : i > 0)) break;
        if (!canon && !min && !delai) break;                       /* MIN=0, TIME=0 */
        if (!canon && delai) {
            if (!min && tics - debut >= delai) break;              /* delai depuis l'appel */
            if (min && i && tics - t->dernier_octet >= delai) break;  /* delai entre deux octets */
        }
        if (nonblock) return i ? (long)i : -EAGAIN;
        int interrompu = dormir(t->pret);
        if (interrompu) return i ? (long)i : interrompu;
        if (t != CONSOLE && !t->maitre) break;                     /* raccroche */
        if ((r = arriere_plan(t, SIGTTIN))) return i ? (long)i : r;
    }
    return (long)i;
}
long tty_ecrit(u32 rdev, u64 buf, u64 n, int nonblock)
{
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return -ENXIO;
    if (m) return maitre_ecrit(t, buf, n, nonblock);
    if (t != CONSOLE && !t->maitre) return -EIO;
    if (t->tio.c_lflag & TOSTOP) { int r = arriere_plan(t, SIGTTOU); if (r) return r; }
    while (t->suspendu) if (dormir(&t->suspendu)) return -ERESTART;
    for (u64 i = 0; i < n; i++) {
        while (t != CONSOLE && place_sortie(t) < 2) {
            if (nonblock) return i ? (long)i : -EAGAIN;
            if (dormir(t->sortie)) return i ? (long)i : -ERESTART;
            if (!t->maitre) return i ? (long)i : -EIO;
        }
        emet(t, ((const u8 *)buf)[i]);
    }
    return (long)n;
}
long tty_ioctl(u32 rdev, int req, u64 arg)
{
    i32 g;
    int m;
    struct tty *t = tty_de(rdev, &m);
    if (!t) return -ENOTTY;
    switch (req) {
    case TIOCGPTN: g = (int)(t - ttys) - 1; return m ? copyout(arg, &g, 4) : -ENOTTY;
    case TIOCSPTLCK:
        if (!m) return -ENOTTY;
        if (copyin(&g, arg, 4)) return -EFAULT;
        t->verrou = g != 0;
        return 0;
    case TCGETS: return copyout(arg, &t->tio, sizeof t->tio);
    case TCSETS: case TCSETSW: case TCSETSF: {
        int r = arriere_plan(t, SIGTTOU);
        if (r) return r;
        struct termios n;
        if (copyin(&n, arg, sizeof n)) return -EFAULT;
        t->tio = n;                               /* la sortie est deja emise : rien a attendre */
        if (!(t->tio.c_lflag & ICANON) && t->nl) {      /* la frappe d'avance devient lisible */
            for (u32 i = 0; i < t->nl; i++) pousse(t, (u8)t->ligne[i]);
            t->nl = 0;
        }
        if (req == TCSETSF) t->lu = t->ecrit, t->nl = 0, reveiller(&t->lu);
        if (!(t->tio.c_iflag & IXON)) t->suspendu = 0, reveiller(&t->suspendu);
        reveiller(t->pret);
        return 0;
    }
    case TCFLSH: {
        int r = arriere_plan(t, SIGTTOU);
        if (r) return r;
        if (arg > TCIOFLUSH) return -EINVAL;
        if (arg != TCOFLUSH) t->lu = t->ecrit, t->nl = 0, reveiller(&t->lu);
        return 0;
    }
    case TCSBRK: return arriere_plan(t, SIGTTOU);    /* drain ; pas de "break" sur ces terminaux */
    case TCXONC: {
        int r = arriere_plan(t, SIGTTOU);
        if (r) return r;
        if (arg == TCOOFF) t->suspendu = 1;
        else if (arg == TCOON) t->suspendu = 0, reveiller(&t->suspendu);
        else if (arg == TCIOFF || arg == TCION) {
            u8 c = t->tio.c_cc[arg == TCIOFF ? VSTOP : VSTART];
            if (t == CONSOLE) serie_putc(c); else emet(t, c);
        } else return -EINVAL;
        return 0;
    }
    case TIOCGWINSZ: return copyout(arg, &t->taille, sizeof t->taille);
    case TIOCSWINSZ: {
        struct winsize w;
        if (copyin(&w, arg, sizeof w)) return -EFAULT;
        int change = w.ws_row != t->taille.ws_row || w.ws_col != t->taille.ws_col;
        t->taille = w;
        if (change && t->fg) signal_groupe(t->fg, SIGWINCH);
        return 0;
    }
    case TIOCGPGRP:
        if (t != CONSOLE && !m && t->session != cur->sid) return -ENOTTY;
        g = t->fg; return copyout(arg, &g, 4);
    case TIOCSPGRP: {
        if (copyin(&g, arg, 4)) return -EFAULT;
        int r = t->session == cur->sid ? arriere_plan(t, SIGTTOU) : 0;
        if (r) return r;
        if (t == CONSOLE && !t->session) t->session = cur->sid;
        if (cur->sid != t->session) return -ENOTTY;
        int ok = 0;
        for (int i = 0; i < NPROC; i++) ok |= procs[i].etat != LIBRE && procs[i].pgid == g && procs[i].sid == t->session;
        if (!ok) return -EPERM;
        t->fg = g; return 0;
    }
    }
    return -EINVAL;
}
void tty_fin_session(int sid)
{
    for (int i = 0; i <= NPTY; i++) {
        struct tty *t = &ttys[i];
        if (sid != t->session) continue;
        if (t->fg) signal_groupe(t->fg, SIGHUP);
        t->session = t->fg = 0;
    }
}
