/* Disque NVMe (d'apres la specification NVM Express) : le premier espace de noms du premier controleur
   devient /dev/nvme, en LECTURE SEULE. Aucune commande d'ecriture, d'effacement ni de formatage n'est
   ecrite ici : un disque qui porte deja des donnees ne peut pas etre modifie par ce pilote.
   Une commande a la fois, attente active, transfert par une page. Essaye sous QEMU seulement. */
#include "pilote.h"

#define NFILE 8                 /* entrees par file */
/* registres */
#define CAP   0x00
#define INTMS 0x0C
#define CC    0x14
#define CSTS  0x1C
#define AQA   0x24
#define ASQ   0x28
#define ACQ   0x30

struct commande_nvme { u32 d0, nsid, reserve[2]; u64 meta, prp1, prp2; u32 d10, d11, d12, d13, d14, d15; };
struct reponse { u32 resultat, reserve; u16 tete, file; u16 id, statut; };
struct file_nvme { struct commande_nvme *sq; volatile struct reponse *cq; u32 queue, tete, phase; int numero; };

static volatile u8 *reg;
static u32 pas, limite;         /* ecart des sonnettes ; delai d'arret et de mise en route, en microsecondes */
static struct file_nvme admin, es;
static u8 *page;
static u64 blocs;
static u32 bloc;                /* octets par bloc : 512 ou 4096 */
static u16 numero_commande;

static u32 r32(u32 o) { return *(volatile u32 *)(reg + o); }
static void w32(u32 o, u32 v) { *(volatile u32 *)(reg + o) = v; }
static void w64(u32 o, u64 v) { w32(o, (u32)v); w32(o + 4, v >> 32); }

static int attend_pret(u32 voulu)
{
    for (u32 i = 0; i < limite; i++) {
        u32 v = r32(CSTS);
        if (v == ~0u || v & 2) return -EIO;             /* disparu, ou en panne */
        if ((v & 1) == voulu) return 0;
        inb(0x80);
    }
    return -EIO;
}

static int envoie(struct file_nvme *f, struct commande_nvme *c)
{
    c->d0 |= (u32)++numero_commande << 16;
    f->sq[f->queue] = *c;
    f->queue = (f->queue + 1) % NFILE;
    barriere();
    w32(0x1000 + 2 * f->numero * pas, f->queue);
    volatile struct reponse *r = &f->cq[f->tete];
    for (u32 i = 0; (r->statut & 1) != f->phase; i++) {
        if (i == 5000000) return -EIO;
        inb(0x80);
    }
    barriere();
    int erreur = r->statut >> 1 || r->id != numero_commande;
    if (++f->tete == NFILE) f->tete = 0, f->phase ^= 1;
    w32(0x1000 + (2 * f->numero + 1) * pas, f->tete);
    return erreur ? -EIO : 0;
}

/* commande d'administration ; les donnees eventuelles passent par la page */
static int administre(u8 code, u32 nsid, u64 adresse, u32 d10, u32 d11)
{
    struct commande_nvme c = { .d0 = code, .nsid = nsid, .prp1 = adresse, .d10 = d10, .d11 = d11 };
    return envoie(&admin, &c);
}

static int file_neuve(struct file_nvme *f, int numero)
{
    f->sq = page_alloc();
    f->cq = page_alloc();
    f->numero = numero; f->phase = 1; f->queue = f->tete = 0;
    return f->sq && f->cq ? 0 : -ENOMEM;
}

static int choix(const struct pci *p) { return p->classe == 0x010802; }
static int sonde(void)
{
    struct pci p;
    if (pci_trouve(choix, &p)) return -ENODEV;
    pci_active(&p);
    u64 base = pci_lit(&p, 0x10) & ~0xFu;
    if ((pci_lit(&p, 0x10) & 6) == 4) base |= (u64)pci_lit(&p, 0x14) << 32;
    if (!(reg = mmio(base, 0x4000))) return -ENODEV;
    u32 bas = r32(CAP), haut = r32(CAP + 4);
    if ((bas & 0xFFFF) + 1 < NFILE || (haut >> 16 & 15)) return -ENODEV;    /* files trop courtes, ou pages de plus de 4 Ko */
    pas = 4u << (haut & 15);
    limite = ((bas >> 24) + 1) * 500000;

    w32(CC, 0);
    if (attend_pret(0)) return -EIO;
    if (file_neuve(&admin, 0) || file_neuve(&es, 1) || !(page = page_alloc())) return -ENOMEM;
    w32(INTMS, ~0u);                                    /* aucune interruption */
    w32(AQA, (NFILE - 1) << 16 | (NFILE - 1));
    w64(ASQ, (u64)admin.sq);
    w64(ACQ, (u64)admin.cq);
    w32(CC, 4u << 20 | 6u << 16 | 1);                   /* reponses de 16 octets, commandes de 64 */
    if (attend_pret(1)) return -EIO;

    if (administre(0x06, 1, (u64)page, 0, 0)) return -EIO;              /* identifie l'espace de noms 1 */
    const u64 *taille = (const u64 *)page;
    u32 format = *(const u32 *)(page + 128 + 4 * (page[26] & 15));
    u32 exposant = format >> 16 & 0xFF;
    if (!*taille || (format & 0xFFFF) || (exposant != 9 && exposant != 12)) return -ENODEV;  /* sans metadonnees */
    blocs = *taille;
    bloc = 1u << exposant;
    administre(0x09, 0, 0, 7, 0);                       /* une file d'entrees-sorties suffit */
    if (administre(0x05, 0, (u64)es.cq, (NFILE - 1) << 16 | 1, 1)) return -EIO;
    if (administre(0x01, 0, (u64)es.sq, (NFILE - 1) << 16 | 1, 1u << 16 | 1)) return -EIO;
    kprintf("[noyau] disque NVMe : %u Mo, /dev/nvme (lecture seule)\n", blocs * bloc >> 20);
    return 0;
}

static long lit(struct file *f, u8 *u, u64 n)
{
    u64 fin = blocs * bloc, fait = 0;
    if (f->off >= fin) return 0;
    if (n > fin - f->off) n = fin - f->off;
    while (fait < n) {
        u64 lba = f->off / bloc, dans = f->off % bloc, k = PAGE - dans;
        if (k > n - fait) k = n - fait;
        struct commande_nvme c = { .d0 = 0x02, .nsid = 1, .prp1 = (u64)page, .d10 = (u32)lba, .d11 = lba >> 32,
                                   .d12 = (dans + k + bloc - 1) / bloc - 1 };      /* lecture */
        if (envoie(&es, &c)) break;
        memcpy(u + fait, page + dans, k);
        fait += k;
        f->off += k;
    }
    return fait || !n ? (long)fait : -EIO;
}
const struct pilote pilote_nvme = { "/dev/nvme", 0400, sonde, lit, NULL, NULL, 1 };
