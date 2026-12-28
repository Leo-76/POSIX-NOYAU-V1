/* /dev/tty01 : le second port serie (COM2), 8 bits sans parite, pour cu. Sans interruption : la lecture
   dort un tic entre deux regards. */
#include "pilote.h"
#include "serie.h"

#define COM2 0x2F8
static int canal;

static void vitesse(u32 bauds)
{
    u32 d = 115200 / bauds;
    outb(COM2 + 3, 0x80);                   /* acces au diviseur */
    outb(COM2, d & 0xFF);
    outb(COM2 + 1, d >> 8);
    outb(COM2 + 3, 0x03);                   /* 8N1 */
}
static int sonde(void)
{
    outb(COM2 + 7, 0x5A);                   /* le registre brouillon repond-il ? */
    if (inb(COM2 + 7) != 0x5A) return -ENODEV;
    outb(COM2 + 1, 0);                      /* pas d'interruption */
    vitesse(9600);
    outb(COM2 + 2, 0x07);                   /* files materielles, videes */
    outb(COM2 + 4, 0x03);                   /* DTR et RTS */
    return 0;
}
static int attends(void)
{
    moi->reveil = tics + 1;
    int interrompu = dormir(&canal);
    moi->reveil = 0;
    return interrompu;
}
static long lit(struct file *f, u8 *u, u64 n)
{
    if (!n) return 0;
    while (!(inb(COM2 + 5) & 1)) {
        if (f->flags & O_NONBLOCK) return -EAGAIN;
        if (attends()) return -EINTR;
    }
    u64 k = 0;
    while (k < n && (inb(COM2 + 5) & 1)) u[k++] = inb(COM2);
    return k;
}
static long ecrit(struct file *f, const u8 *u, u64 n)
{
    (void)f;
    u64 limite = tics + HZ;
    for (u64 k = 0; k < n; k++) {
        while (!(inb(COM2 + 5) & 0x20)) {
            if (tics > limite) return k ? (long)k : -EIO;
            if (attends()) return k ? (long)k : -EINTR;
        }
        outb(COM2, u[k]);
        limite = tics + HZ;
    }
    return n;
}
static long commande(int req, u64 arg)
{
    if (req != SERIE_VITESSE) return -ENOTTY;
    if (arg < 50 || arg > 115200) return -EINVAL;
    vitesse(arg);
    return 0;
}
const struct pilote pilote_serie = { "/dev/tty01", 0600, sonde, lit, ecrit, commande, 0 };
