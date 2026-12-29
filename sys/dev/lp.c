/* Port parallele du PC (LPT1, 0x378) : /dev/lp0 envoie les octets tels quels, au protocole Centronics.
   Le sondage ne voit que le port, pas l'imprimante : sans elle, l'ecriture echoue. */
#include "pilote.h"

#define DONNEES 0x378
#define ETAT    0x379              /* bit 7 : libre ; bit 5 : plus de papier ; bit 4 : en ligne ; bit 3 : pas d'erreur */
#define COMMANDE 0x37A             /* bit 0 : impulsion ; bit 2 : pas de remise a zero ; bit 3 : selection */

static int sonde(void)
{
    outb(COMMANDE, 0x0C);
    outb(DONNEES, 0x55);
    if (inb(DONNEES) != 0x55) return -ENODEV;
    outb(DONNEES, 0xAA);
    return inb(DONNEES) == 0xAA ? 0 : -ENODEV;
}
static long ecrit(struct file *f, const u8 *b, u64 n)
{
    (void)f;
    if (n > 4096) n = 4096;                 /* le noyau n'est pas preemptible : par petits blocs */
    u64 i;
    for (i = 0; i < n; i++) {
        u8 e;
        long tours = 100000;
        while (!((e = inb(ETAT)) & 0x80) && --tours) inb(0x80);
        if (!tours || e == 0xFF || (e & 0x20) || !(e & 0x08)) return i ? (long)i : -EIO;
        u8 c;
        if (copyin(&c, (u64)b + i, 1)) return i ? (long)i : -EFAULT;
        outb(DONNEES, c);
        outb(COMMANDE, 0x0D); inb(0x80);
        outb(COMMANDE, 0x0C);
    }
    return (long)i;
}
const struct pilote pilote_lp = { "/dev/lp0", 0222, sonde, NULL, ecrit, NULL, 0 };
