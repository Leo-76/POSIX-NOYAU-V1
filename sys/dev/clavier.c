/* /dev/clavier : lire ou remplacer les tables du clavier PS/2 (3 x 0x59 octets : normal, majuscule, AltGr).
   F11 et F12 reviennent aux tables du noyau. */
#include "pilote.h"
#include "claviers.h"

#define TAILLE (3 * CLAVIER_TOUCHES)
const u8 *clavier_charge;
static u8 table[TAILLE];

static int sonde(void) { return 0; }
/* tant que rien n'est charge, la lecture rend la table AZERTY du noyau */
static long lit(struct file *f, u8 *u, u64 n)
{
    u8 t[TAILLE];
    if (clavier_charge) memcpy(t, table, TAILLE);
    else {
        memcpy(t, kb_az_n, CLAVIER_TOUCHES);
        memcpy(t + CLAVIER_TOUCHES, kb_az_m, CLAVIER_TOUCHES);
        memcpy(t + 2 * CLAVIER_TOUCHES, kb_az_a, CLAVIER_TOUCHES);
    }
    if (f->off >= TAILLE) return 0;
    if (n > TAILLE - f->off) n = TAILLE - f->off;
    memcpy(u, t + f->off, n);
    f->off += n;
    return (long)n;
}
static long ecrit(struct file *f, const u8 *u, u64 n)
{
    if (n != TAILLE) return -EINVAL;         /* une table entiere en une fois */
    memcpy(table, u, TAILLE);
    clavier_charge = table;
    return TAILLE;
}
const struct pilote pilote_clavier = { "/dev/clavier", 0644, sonde, lit, ecrit, NULL, 0 };
