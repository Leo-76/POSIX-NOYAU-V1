/* Carte reseau Intel 82540EM (e1000) : /dev/reseau echange des trames Ethernet entieres.
   read rend une trame, ou 0 s'il n'y en a pas ; write en envoie une. ioctl RESEAU_MAC : l'adresse. */
#include "pilote.h"
#include "reseau_dev.h"

#define NRX 16
#define NTX 8
#define TAMPON 2048

struct desc_rx { u64 adr; u16 longueur, somme; u8 etat, erreurs; u16 special; };
struct desc_tx { u64 adr; u16 longueur; u8 cso, cmd, etat, css; u16 special; };
static volatile struct desc_rx rx[NRX] __attribute__((aligned(16)));
static volatile struct desc_tx tx[NTX] __attribute__((aligned(16)));
static u8 tampons_rx[NRX][TAMPON], tampons_tx[NTX][TAMPON];
static volatile u8 *reg;
static u32 prochain_rx, prochain_tx;
static u8 mac[6];

static u32 r(int o) { return *(volatile u32 *)(reg + o); }
static void w(int o, u32 v) { *(volatile u32 *)(reg + o) = v; }

static int choix(const struct pci *p) { return p->vendeur == 0x8086 && p->produit == 0x100E; }
static int sonde(void)
{
    struct pci p;
    if (pci_trouve(choix, &p)) return -ENODEV;
    pci_active(&p);
    if (!(reg = mmio(pci_lit(&p, 0x10) & ~0xFu, 0x20000))) return -ENODEV;
    w(0x00D8, ~0u);                                       /* aucune interruption */
    w(0x0000, r(0x0000) | 0x40);                          /* lien actif */
    for (int i = 0; i < 128; i++) w(0x5200 + 4 * i, 0);   /* table multicast vide */
    u32 bas = r(0x5400), haut = r(0x5404);
    for (int i = 0; i < 4; i++) mac[i] = bas >> (8 * i);
    mac[4] = haut; mac[5] = haut >> 8;
    for (int i = 0; i < NRX; i++) rx[i].adr = (u64)tampons_rx[i];
    w(0x2800, (u32)(u64)rx); w(0x2804, 0); w(0x2808, sizeof rx); w(0x2810, 0); w(0x2818, NRX - 1);
    w(0x0100, 1u << 1 | 1u << 15 | 1u << 26);             /* reception, diffusion, CRC retire */
    for (int i = 0; i < NTX; i++) tx[i].adr = (u64)tampons_tx[i], tx[i].etat = 1;
    w(0x3800, (u32)(u64)tx); w(0x3804, 0); w(0x3808, sizeof tx); w(0x3810, 0); w(0x3818, 0);
    w(0x0410, 10 | 8 << 10 | 6 << 20);
    w(0x0400, 1u << 1 | 1u << 3 | 0x10 << 4 | 0x40 << 12);
    return 0;
}

static long lit(struct file *f, u8 *u, u64 n)
{
    volatile struct desc_rx *d = &rx[prochain_rx];
    if (!(d->etat & 1)) return 0;
    barriere();
    u64 l = d->longueur;
    if (l > TAMPON) l = TAMPON;
    if (l > n) l = n;                                     /* le reste de la trame est perdu */
    memcpy(u, tampons_rx[prochain_rx], l);
    d->etat = 0;
    w(0x2818, prochain_rx);
    prochain_rx = (prochain_rx + 1) % NRX;
    return (long)l;
}
static long ecrit(struct file *f, const u8 *u, u64 n)
{
    if (n < 14 || n > TRAME_MAX) return -EINVAL;
    volatile struct desc_tx *d = &tx[prochain_tx];
    if (!(d->etat & 1)) return -EAGAIN;
    memcpy(tampons_tx[prochain_tx], u, n);
    d->longueur = n; d->etat = 0; d->cmd = 1 | 2 | 8;     /* fin de trame, CRC, compte rendu */
    barriere();
    prochain_tx = (prochain_tx + 1) % NTX;
    w(0x3818, prochain_tx);
    for (int i = 0; i < 100000 && !(d->etat & 1); i++) inb(0x80);
    return d->etat & 1 ? (long)n : -EIO;
}
static long ioctl(int req, u64 arg)
{
    return req == RESEAU_MAC ? copyout(arg, mac, sizeof mac) : -EINVAL;
}
const struct pilote pilote_reseau = { "/dev/reseau", 0600, sonde, lit, ecrit, ioctl, 0 };
