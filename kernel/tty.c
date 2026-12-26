/* Terminal unique : liaison serie + ecran VGA + clavier PS/2, discipline de ligne termios */
#include "k.h"
#include "claviers.h"
#define COM 0x3F8
#define TAILLE 1024
#define FIN 0x100                       /* marque Ctrl-D dans le tampon */
static struct termios tio;
static u16 pret[TAILLE]; static u32 lu, ecrit;
static char ligne[256]; static u32 nl;
static int fg, session, suspendu;
static u64 dernier_octet;
#define EST(c, i) ((c) && (c) == tio.c_cc[i])       /* 0 = _POSIX_VDISABLE */

static volatile u16 *const vga = (volatile u16 *)0xB8000;
static int cx, cy, esc;
static void vga_putc(u8 c)
{
    if (esc) { if (c >= '@' && c <= '~' && c != '[') esc = 0; return; }
    if (c == 27) { esc = 1; return; }
    if (c == '\n') cy++;
    else if (c == '\r') cx = 0;
    else if (c == '\b') { if (cx) cx--; else if (cy) cy--, cx = 79; }
    else if (c == '\t') cx = (cx + 8) & ~7;
    else if (c >= 32) vga[cy * 80 + cx++] = 0x0700 | c;
    if (cx >= 80) cx = 0, cy++;
    if (cy >= 25) {
        for (int i = 0; i < 80 * 24; i++) vga[i] = vga[i + 80];
        for (int i = 80 * 24; i < 80 * 25; i++) vga[i] = 0x0720;
        cy = 24;
    }
    u16 p = cy * 80 + cx;
    outb(0x3D4, 14); outb(0x3D5, p >> 8); outb(0x3D4, 15); outb(0x3D5, p & 255);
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
void tty_init(void)
{
    outb(COM + 1, 0); outb(COM + 3, 0x80); outb(COM, 1); outb(COM + 1, 0);
    outb(COM + 3, 3); outb(COM + 2, 0xC7); outb(COM + 4, 0x0B); outb(COM + 1, 1);
    serie = inb(COM + 5) != 0xFF;
    for (int i = 0; i < 80 * 25; i++) vga[i] = 0x0720;
    tio.c_iflag = ICRNL; tio.c_oflag = OPOST; tio.c_lflag = ISIG | ICANON | ECHO | ECHOE;
    tio.c_cc[VINTR] = 3; tio.c_cc[VQUIT] = 28; tio.c_cc[VERASE] = 127; tio.c_cc[VKILL] = 21;
    tio.c_cc[VEOF] = 4; tio.c_cc[VSUSP] = 26; tio.c_cc[VMIN] = 1; tio.c_cc[VSTART] = 17; tio.c_cc[VSTOP] = 19;
    tio.c_cflag = CS8 | CREAD | CLOCAL; tio.c_lflag |= ECHOK; tio.c_ispeed = tio.c_ospeed = 115200;
}
static void pousse(u16 c) { if (ecrit - lu < TAILLE) pret[ecrit++ % TAILLE] = c; }
static void echo(u8 c)
{
    if (!(tio.c_lflag & ECHO) && !(c == '\n' && (tio.c_lflag & ECHONL) && (tio.c_lflag & ICANON))) return;
    if (c < 32 && c != '\n' && c != '\t') { console_putc('^'); console_putc(c + 64); }
    else console_putc(c);
}
static void efface_un(void)
{
    nl--;
    if ((tio.c_lflag & ECHO) && (tio.c_lflag & ECHOE)) { console_putc('\b'); console_putc(' '); console_putc('\b'); }
}
void tty_recoit(u8 c)
{
    if (tio.c_iflag & ISTRIP) c &= 0x7f;
    if (c == '\r') { if (tio.c_iflag & IGNCR) return; if (tio.c_iflag & ICRNL) c = '\n'; }
    else if (c == '\n' && (tio.c_iflag & INLCR)) c = '\r';
    if (tio.c_iflag & IXON) {
        if (c && c == tio.c_cc[VSTOP]) { suspendu = 1; return; }
        if (c && c == tio.c_cc[VSTART]) { suspendu = 0; reveiller(&suspendu); return; }
    }
    if (tio.c_lflag & ISIG) {
        int s = EST(c, VINTR) ? SIGINT : EST(c, VQUIT) ? SIGQUIT : EST(c, VSUSP) ? SIGTSTP : 0;
        if (s) { if (!(tio.c_lflag & NOFLSH)) nl = 0, lu = ecrit; echo(c); echo('\n'); if (fg) signal_groupe(fg, s); return; }
    }
    if (!(tio.c_lflag & ICANON)) { pousse(c); echo(c); dernier_octet = tics; reveiller(pret); return; }
    if (EST(c, VERASE) || c == '\b') { if (nl) efface_un(); return; }
    if (EST(c, VKILL)) { while (nl) efface_un(); return; }
    if (EST(c, VEOF)) {
        for (u32 i = 0; i < nl; i++) pousse((u8)ligne[i]);
        if (!nl) pousse(FIN);
        nl = 0; reveiller(pret); return;
    }
    echo(c);
    if (c == '\n' || EST(c, VEOL)) {
        for (u32 i = 0; i < nl; i++) pousse((u8)ligne[i]);
        pousse(c); nl = 0; reveiller(pret);
    } else if (nl < sizeof ligne) ligne[nl++] = c;
}
void serie_irq(void) { while (serie && (inb(COM + 5) & 1)) tty_recoit(inb(COM)); }

static int azerty = 1;
void clavier_qwerty(void) { azerty = 0; }
int tty_pret(void) { return lu != ecrit; }
static void touche(u8 sc)
{
    static int maj, ctrl, e0, altgr, caps;
    if (sc == 0xE0) { e0 = 1; return; }
    int rel = sc & 0x80; sc &= 0x7F;
    int etendu = e0; e0 = 0;
    if (sc == 0x38) { altgr = !rel; return; }
    if (sc == 0x1D) { ctrl = !rel; return; }
    if (etendu) {                               /* fleches : memes suites qu'un terminal VT100 */
        int f = sc == 0x48 ? 'A' : sc == 0x50 ? 'B' : sc == 0x4D ? 'C' : sc == 0x4B ? 'D' : 0;
        if (f && !rel) { tty_recoit(27); tty_recoit('['); tty_recoit(f); }
        return;
    }
    if (sc == 0x2A || sc == 0x36) { maj = !rel; return; }
    if (rel) return;
    if (sc == 0x3A) { caps = !caps; return; }
    if (sc == 0x57) { azerty = 1; kprintf("\n[clavier AZERTY]\n"); return; }
    if (sc == 0x58) { azerty = 0; kprintf("\n[clavier QWERTY]\n"); return; }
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

/* un processus en arriere-plan qui utilise le terminal est arrete */
static int arriere_plan(int sig)
{
    if (cur->sid != session || cur->pgid == fg) return 0;
    if ((moi->bloques & BIT(sig)) || cur->act[sig].sa_handler == SIG_IGN) return sig == SIGTTIN ? -EIO : 0;
    if (groupe_orphelin(cur->pgid, NULL)) return -EIO;
    signal_groupe(cur->pgid, sig);
    return -ERESTART;
}
static u32 copie(u64 buf, u64 i, u64 n)
{
    while (i < n && lu != ecrit) {
        u16 c = pret[lu % TAILLE];
        if (c == FIN) { if (!i) lu++; break; }
        lu++;
        ((char *)buf)[i++] = (char)c;
        if ((tio.c_lflag & ICANON) && (c == '\n' || EST(c, VEOL))) break;
    }
    return (u32)i;
}
/* reveil periodique des lectures temporisees */
void tty_minuteur(void) { reveiller(pret); }
long tty_lit(u64 buf, u64 n, int nonblock)
{
    int r = arriere_plan(SIGTTIN);
    if (r) return r;
    if (!n) return 0;
    int canon = tio.c_lflag & ICANON;
    u64 min = canon ? 1 : tio.c_cc[VMIN], delai = canon ? 0 : tio.c_cc[VTIME] * (HZ / 10);
    if (min > n) min = n;
    u64 debut = tics, i = 0;
    for (;;) {
        int avait = lu != ecrit;
        i = copie(buf, i, n);
        if (canon ? avait : (min ? i >= min : i > 0)) break;
        if (!canon && !min && !delai) break;                       /* MIN=0, TIME=0 */
        if (!canon && delai) {
            if (!min && tics - debut >= delai) break;              /* delai depuis l'appel */
            if (min && i && tics - dernier_octet >= delai) break;  /* delai entre deux octets */
        }
        if (nonblock) return i ? (long)i : -EAGAIN;
        int interrompu = dormir(pret);
        if (interrompu) return i ? (long)i : interrompu;
        if ((r = arriere_plan(SIGTTIN))) return i ? (long)i : r;
    }
    return (long)i;
}
long tty_ecrit(u64 buf, u64 n)
{
    if (tio.c_lflag & TOSTOP) { int r = arriere_plan(SIGTTOU); if (r) return r; }
    while (suspendu) if (dormir(&suspendu)) return -ERESTART;
    for (u64 i = 0; i < n; i++) console_putc(((char *)buf)[i]);
    return (long)n;
}
long tty_ioctl(int req, u64 arg)
{
    i32 g;
    switch (req) {
    case TCGETS: return copyout(arg, &tio, sizeof tio);
    case TCSETS: case TCSETSW: case TCSETSF: {
        int r = arriere_plan(SIGTTOU);
        if (r) return r;
        struct termios t;
        if (copyin(&t, arg, sizeof t)) return -EFAULT;
        tio = t;                                  /* la sortie est deja emise : rien a attendre */
        if (!(tio.c_lflag & ICANON) && nl) {      /* la frappe d'avance devient lisible */
            for (u32 i = 0; i < nl; i++) pousse((u8)ligne[i]);
            nl = 0;
        }
        if (req == TCSETSF) lu = ecrit, nl = 0;
        if (!(tio.c_iflag & IXON)) suspendu = 0, reveiller(&suspendu);
        reveiller(pret);
        return 0;
    }
    case TCFLSH: {
        int r = arriere_plan(SIGTTOU);
        if (r) return r;
        if (arg > TCIOFLUSH) return -EINVAL;
        if (arg != TCOFLUSH) lu = ecrit, nl = 0;
        return 0;
    }
    case TCSBRK: return arriere_plan(SIGTTOU);    /* drain ; pas de "break" sur la console */
    case TCXONC: {
        int r = arriere_plan(SIGTTOU);
        if (r) return r;
        if (arg == TCOOFF) suspendu = 1;
        else if (arg == TCOON) suspendu = 0, reveiller(&suspendu);
        else if (arg == TCIOFF) serie_putc(tio.c_cc[VSTOP]);
        else if (arg == TCION) serie_putc(tio.c_cc[VSTART]);
        else return -EINVAL;
        return 0;
    }
    case TIOCGPGRP: g = fg; return copyout(arg, &g, 4);
    case TIOCSPGRP: {
        if (copyin(&g, arg, 4)) return -EFAULT;
        int r = session == cur->sid ? arriere_plan(SIGTTOU) : 0;
        if (r) return r;
        if (!session) session = cur->sid;
        if (cur->sid != session) return -ENOTTY;
        int ok = 0;
        for (int i = 0; i < NPROC; i++) ok |= procs[i].etat != LIBRE && procs[i].pgid == g && procs[i].sid == session;
        if (!ok) return -EPERM;
        fg = g; return 0;
    }
    }
    return -EINVAL;
}
void tty_fin_session(int sid)
{
    if (sid != session) return;
    if (fg) signal_groupe(fg, SIGHUP);
    session = fg = 0;
}
