/* Materiel propre aux plateformes AMD (processeur Zen et son concentrateur FCH), ecrit pour ce systeme :
   /dev/temperature (capteur du processeur), /dev/smbus (adresses qui repondent sur le bus SMBus, en lecture
   seulement) et l'extinction par le registre ACPI du FCH. Rien de cela n'est emule par QEMU : presents
   seulement si le pont hote est d'AMD. */
#include "pilote.h"

static const struct pci hote = { 0, 0, 0, 0, 0, 0 };
static int amd(void) { return (pci_lit(&hote, 0) & 0xFFFF) == 0x1022; }

/* ---------- texte ---------- */
static u32 ajoute(char *o, u32 n, const char *s) { while (*s) o[n++] = *s++; return n; }
static u32 decimal(char *o, u32 n, u32 v)
{
    char t[12];
    int i = 0;
    do t[i++] = '0' + v % 10; while (v /= 10);
    while (i) o[n++] = t[--i];
    return n;
}
static long rend(struct file *f, u8 *u, u64 n, const char *texte, u32 taille)
{
    if (f->off >= taille) return 0;
    if (n > taille - f->off) n = taille - f->off;
    memcpy(u, texte + f->off, n);
    f->off += n;
    return (long)n;
}

/* ---------- temperature : registre THM_TCON_CUR_TMP, atteint par le reseau interne (SMN) du pont hote ---------- */
static u32 smn(u32 adresse)
{
    pci_ecrit(&hote, 0x60, adresse);
    return pci_lit(&hote, 0x64);
}
static int famille(void)
{
    u32 a, b, c, d;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(1), "c"(0));
    return (a >> 8 & 15) + (a >> 20 & 255);
}
static int millidegres(void)
{
    u32 v = smn(0x00059800);
    int t = (v >> 21) * 125;
    if (v & 1u << 19) t -= 49000;                 /* echelle decalee de 49 degres */
    return t;
}
static int sonde_temperature(void) { return amd() && famille() >= 0x17 && millidegres() > 0 && millidegres() < 150000 ? 0 : -ENODEV; }
static long lit_temperature(struct file *f, u8 *u, u64 n)
{
    static char t[24];
    static u32 taille;
    if (!f->off) {                                /* une mesure par lecture depuis le debut */
        int m = millidegres();
        if (m < 0) m = 0;
        taille = decimal(t, 0, m / 1000);
        t[taille++] = '.';
        taille = decimal(t, taille, m % 1000 / 100);
        taille = ajoute(t, taille, " C\n");
    }
    return rend(f, u, n, t, taille);
}
const struct pilote pilote_temperature = { "/dev/temperature", 0444, sonde_temperature, lit_temperature, NULL, NULL, 0 };

/* ---------- SMBus du FCH : on demande un octet a chaque adresse, sans jamais rien ecrire aux appareils ---------- */
#define SMB 0xB00
#define ETAT (SMB + 0)
#define CONTROLE (SMB + 2)
#define ADRESSE (SMB + 4)
static int repond(int a)
{
    for (int i = 0; i < 10000 && inb(ETAT) & 1; i++) inb(0x80);
    if (inb(ETAT) & 1) return 0;                  /* bus occupe : on n'y touche pas */
    outb(ETAT, 0xFF);
    outb(ADRESSE, a << 1 | 1);                    /* sens : lecture */
    outb(CONTROLE, 0x44);                         /* "receive byte", depart */
    int e = 1;
    for (int i = 0; i < 20000 && (e & 1 || !(e & 0x1E)); i++) { inb(0x80); e = inb(ETAT); }
    outb(ETAT, 0xFF);
    return (e & 0x1E) == 2;                       /* fini, sans erreur */
}
static int choix_smbus(const struct pci *p) { return p->vendeur == 0x1022 && p->classe == 0x0C0500; }
static int sonde_smbus(void) { struct pci p; return amd() && !pci_trouve(choix_smbus, &p) && inb(ETAT) != 0xFF ? 0 : -ENODEV; }
static long lit_smbus(struct file *f, u8 *u, u64 n)
{
    static char t[1024];
    static u32 taille;
    if (!f->off) {
        taille = 0;
        for (int a = 0x08; a < 0x78 && taille < sizeof t - 16; a++) {
            if (!repond(a)) continue;
            char h[5] = { '0', 'x', "0123456789abcdef"[a >> 4], "0123456789abcdef"[a & 15], 0 };
            taille = ajoute(t, taille, h);
            if (a >= 0x50 && a <= 0x57) taille = ajoute(t, taille, " memoire (SPD)");
            t[taille++] = '\n';
        }
    }
    return rend(f, u, n, t, taille);
}
const struct pilote pilote_smbus = { "/dev/smbus", 0400, sonde_smbus, lit_smbus, NULL, NULL, 0 };

/* ---------- extinction : PM1a_CNT du FCH, etat S5 (type 5 sur ces plateformes) ---------- */
static u8 pm(u8 registre) { outb(0xCD6, registre); return inb(0xCD7); }
void amd_eteint(void)
{
    if (!amd()) return;
    u16 p = pm(0x62) | pm(0x63) << 8;             /* AcpiPm1CntBlk */
    if (!p || p == 0xFFFF) return;
    u16 v = inw_p(p);
    outw(p, (v & ~(7u << 10)) | 5u << 10 | 1u << 13);
}
