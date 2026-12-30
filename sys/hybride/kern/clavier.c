/* Clavier PS/2 (IRQ 1) : codes du jeu 1, tables AZERTY de V1 (sys/dev/claviers.h). */
#include "noyau.h"
#define CLAVIER_TOUCHES 0x59             /* comme dans sys/dev/pilote.h */
#include "../../dev/claviers.h"
static int maj, ctrl, altgr, verrou, etendu;

/* rend le caractere tape, ou -1 (touche relachee, modificateur, touche sans caractere) */
static int traduit(uint8_t code)
{
    if (code == 0xE0) { etendu = 1; return -1; }
    int relache = code & 0x80, e = etendu;
    etendu = 0;
    code &= 0x7F;
    if (code == 0x2A || code == 0x36) { maj = !relache; return -1; }
    if (code == 0x1D) { ctrl = !relache; return -1; }
    if (code == 0x38) { if (e) altgr = !relache; return -1; }
    if (relache) return -1;
    if (code == 0x3A) { verrou = !verrou; return -1; }
    if (code >= CLAVIER_TOUCHES) return -1;
    int c = altgr ? kb_az_a[code] : maj ? kb_az_m[code] : kb_az_n[code];
    if (verrou && !altgr && !maj && c >= 'a' && c <= 'z') c -= 32;
    if (!c) return -1;
    if (ctrl) return (c | 32) >= 'a' && (c | 32) <= 'z' ? c & 31 : c == '*' ? 28 : -1;   /* ^\ sur AZERTY */
    return c == 8 ? 127 : c;                  /* la touche d'effacement vaut DEL, comme sur le port serie */
}

void clavier_interruption(void)               /* appelee apres l'acquittement de l'IRQ 1 */
{
    while (inb(0x64) & 1) {
        int c = traduit(inb(0x60));
        if (c >= 0) tty_frappe(c);
    }
    tty_reveille();
}
