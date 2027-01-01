/* Carte son AC97 (Intel 82801AA), ou a defaut HD Audio (dev/son_hda) : /dev/son joue du PCM 16 bits signe, stereo, 48 000 Hz.
   write attend la fin de la lecture du bloc qu'il a pris (64 Ko au plus). */
#include "pilote.h"

#define BLOC 4096
#define NBLOCS 16
struct desc { u32 adr; u16 echantillons, drapeaux; };
static struct desc liste[32] __attribute__((aligned(8)));
static u8 tampons[NBLOCS][BLOC] __attribute__((aligned(4)));
static u16 melangeur, maitre;
static int occupe;
static int haute_definition;        /* la carte est une HD Audio */

#include "son_hda/hda.c"

static int choix(const struct pci *p) { return p->vendeur == 0x8086 && p->produit == 0x2415; }
static int sonde(void)
{
    struct pci p;
    if (pci_trouve(choix, &p)) {
        int r = sonde_hda();
        haute_definition = !r;
        return r;
    }
    pci_active(&p);
    melangeur = pci_lit(&p, 0x10) & ~3u;
    maitre = pci_lit(&p, 0x14) & ~3u;
    outl(maitre + 0x2C, 2);                               /* sortie de la remise a zero */
    for (int i = 0; i < 100000; i++) inb(0x80);
    outw(melangeur + 0x00, 0);
    outw(melangeur + 0x02, 0);                            /* volume general au maximum */
    outw(melangeur + 0x18, 0x0808);                       /* PCM a 0 dB */
    return 0;
}

static void arrete(void)
{
    outb(maitre + 0x1B, 0);
    outb(maitre + 0x1B, 2);                               /* remise a zero du canal de sortie */
    for (int i = 0; i < 100000 && (inb(maitre + 0x1B) & 2); i++) inb(0x80);
}

static long ecrit(struct file *f, const u8 *u, u64 n)
{
    if (n % 4) return -EINVAL;                            /* trames de deux echantillons */
    if (!n) return 0;
    if (occupe) return -EBUSY;
    if (n > NBLOCS * BLOC) n = NBLOCS * BLOC;
    occupe = 1;
    if (haute_definition) {
        for (u64 fait = 0; fait < n; fait += BLOC) memcpy(tampons[fait / BLOC], u + fait, n - fait < BLOC ? n - fait : BLOC);
        long r = joue_hda(n);
        occupe = 0;
        return r ? r : (long)n;
    }
    arrete();
    int blocs = 0;
    for (u64 fait = 0; fait < n; fait += BLOC, blocs++) {
        u64 k = n - fait < BLOC ? n - fait : BLOC;
        memcpy(tampons[blocs], u + fait, k);
        liste[blocs] = (struct desc){ (u32)(u64)tampons[blocs], k / 2, 0 };
    }
    barriere();
    outl(maitre + 0x10, (u32)(u64)liste);
    outb(maitre + 0x15, blocs - 1);                       /* dernier descripteur valide */
    outb(maitre + 0x1B, 1);
    /* le bloc dure 0,34 s au plus : on dort, et on abandonne apres 3 s */
    u64 limite = tics + 3 * HZ;
    long r = (long)n;
    while (!(inw_p(maitre + 0x16) & 1)) {
        if (tics > limite) { r = -EIO; break; }
        moi->reveil = tics + 2;
        int interrompu = dormir(&occupe);
        moi->reveil = 0;
        if (interrompu) { r = -EINTR; break; }
    }
    arrete();
    occupe = 0;
    return r;
}
const struct pilote pilote_son = { "/dev/son", 0666, sonde, NULL, ecrit, NULL, 0 };
