static void touche(u8 sc)
{
    static int maj, ctrl, e0, altgr, caps;
    if (sc == 0xE0) { e0 = 1; return; }
    int rel = sc & 0x80; sc &= 0x7F;
    int etendu = e0; e0 = 0;
    if (sc == 0x38) { altgr = !rel; return; }
    if (sc == 0x1D) { ctrl = !rel; return; }
    /* pave numerique : toujours des chiffres, comme avec Verr Num allume (pas de bascule) */
    u8 pave = 0;
    if (!etendu && sc >= 0x47 && sc <= 0x53) pave = "789-456+1230."[sc - 0x47];
    else if (etendu && sc == 0x35) pave = '/';
    else if (etendu && sc == 0x1C) pave = '\n';
    if (pave) { if (!rel) tty_recoit(pave); return; }
    if (etendu) {                               /* fleches : memes suites qu'un terminal VT100 */
        int f = sc == 0x48 ? 'A' : sc == 0x50 ? 'B' : sc == 0x4D ? 'C' : sc == 0x4B ? 'D' : sc == 0x47 ? 'H' : sc == 0x4F ? 'F' : 0;
        int g = sc == 0x52 ? '2' : sc == 0x53 ? '3' : sc == 0x49 ? '5' : sc == 0x51 ? '6' : 0;     /* inser, suppr, page */
        if ((f || g) && !rel) { tty_recoit(27); tty_recoit('['); tty_recoit(f ? f : g); if (g) tty_recoit('~'); }
        return;
    }
    if (sc == 0x2A || sc == 0x36) { maj = !rel; return; }
    if (rel) return;
    if (sc == 0x3A) { caps = !caps; return; }
    if (sc == 0x57) { azerty = 1; clavier_charge = NULL; kprintf("\n[clavier AZERTY]\n"); return; }
    if (sc == 0x58) { azerty = 0; clavier_charge = NULL; kprintf("\n[clavier QWERTY]\n"); return; }
    if (sc >= 0x3B && sc <= 0x44) {          /* F1 a F10, comme un xterm (F11 et F12 : disposition) */
        static const char *const f[] = { "OP", "OQ", "OR", "OS", "[15~", "[17~", "[18~", "[19~", "[20~", "[21~" };
        tty_recoit(27);
        for (const char *p = f[sc - 0x3B]; *p; p++) tty_recoit(*p);
        return;
    }
    if (sc > 0x56) return;
    u8 c;
    const u8 *t = clavier_charge;          /* table chargee par /dev/clavier */
    if (t) {
        int m = maj ^ (caps && t[sc] >= 'a' && t[sc] <= 'z');
        c = t[(altgr ? 2 : m ? 1 : 0) * CLAVIER_TOUCHES + sc];
    } else if (altgr && azerty) c = kb_az_a[sc];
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

/* meme traitement pour un clavier USB (dev/usb.c) */
void clavier_code(u8 sc) { touche(sc); }
