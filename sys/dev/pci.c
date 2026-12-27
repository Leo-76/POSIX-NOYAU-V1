/* Bus PCI : configuration par les ports 0xCF8/0xCFC, /dev/pci liste les appareils trouves au demarrage */
#include "pilote.h"

extern u64 pd_noyau[];

static u32 adresse(const struct pci *p, int r) { return 0x80000000u | (u32)p->bus << 16 | (u32)p->dev << 11 | (u32)p->fn << 8 | (r & 0xFC); }
u32 pci_lit(const struct pci *p, int r) { outl(0xCF8, adresse(p, r)); return inl(0xCFC); }
void pci_ecrit(const struct pci *p, int r, u32 v) { outl(0xCF8, adresse(p, r)); outl(0xCFC, v); }

/* appelle choix pour chaque appareil jusqu'a ce qu'il rende non nul */
int pci_trouve(int (*choix)(const struct pci *), struct pci *res)
{
    for (int bus = 0; bus < 256; bus++)
        for (int dev = 0; dev < 32; dev++)
            for (int fn = 0; fn < 8; fn++) {
                struct pci p = { bus, dev, fn, 0, 0, 0 };
                u32 id = pci_lit(&p, 0);
                if ((id & 0xFFFF) == 0xFFFF) { if (!fn) break; continue; }
                p.vendeur = id; p.produit = id >> 16; p.classe = pci_lit(&p, 8) >> 8;
                if (choix(&p)) { if (res) *res = p; return 0; }
                if (!fn && !(pci_lit(&p, 0x0C) & 0x800000)) break;    /* une seule fonction */
            }
    return -ENODEV;
}

void pci_active(const struct pci *p) { pci_ecrit(p, 4, (pci_lit(p, 4) & 0xFFFF) | 7); }

/* Les registres sont au-dela du premier Go, que seul le noyau projette : on reserve pour eux les
   16 derniers Mo de ce Go (pages de 2 Mo sans cache), partages par tous les processus. */
#define FENETRE 504
volatile u8 *mmio(u64 physique, u64 taille)
{
    static int suivante = FENETRE;
    if (pages_totales() * PAGE >= (u64)FENETRE << 21) return NULL;    /* la RAM occupe la fenetre */
    u64 debut = physique & ~0x1FFFFFUL, n = (physique + taille - debut + 0x1FFFFF) >> 21;
    if (!physique || suivante + n > 512) return NULL;
    u8 *r = (u8 *)((u64)suivante << 21) + (physique - debut);
    for (u64 i = 0; i < n; i++) pd_noyau[suivante++] = (debut + (i << 21)) | 0x9B;  /* present, ecriture, sans cache, 2 Mo */
    u64 cr3;
    __asm__ volatile("mov %%cr3,%0; mov %0,%%cr3" : "=r"(cr3) :: "memory");
    return r;
}

/* ---------- /dev/pci ---------- */
static char liste[2048];
static u32 taille;

static void hexa(u32 v, int chiffres) { while (chiffres--) liste[taille++] = "0123456789abcdef"[v >> (4 * chiffres) & 15]; }
/* bus:appareil.fonction vendeur:produit classe */
static int ajoute(const struct pci *p)
{
    if (taille + 32 > sizeof liste) return 1;
    hexa(p->bus, 2); liste[taille++] = ':'; hexa(p->dev, 2); liste[taille++] = '.'; hexa(p->fn, 1); liste[taille++] = ' ';
    hexa(p->vendeur, 4); liste[taille++] = ':'; hexa(p->produit, 4); liste[taille++] = ' ';
    hexa(p->classe, 6); liste[taille++] = '\n';
    return 0;
}
static int sonde(void) { pci_trouve(ajoute, NULL); return !taille; }
static long lit(struct file *f, u8 *u, u64 n)
{
    if (f->off >= taille) return 0;
    if (n > taille - f->off) n = taille - f->off;
    memcpy(u, liste + f->off, n);
    f->off += n;
    return (long)n;
}
const struct pilote pilote_pci = { "/dev/pci", 0444, sonde, lit, NULL, NULL, 0 };
