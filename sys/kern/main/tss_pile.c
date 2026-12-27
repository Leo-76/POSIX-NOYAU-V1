u64 tics, heure_frac; time_t heure_boot;
extern u64 vecteurs[]; extern char fin_noyau[];
struct binaire { const char *nom; const u8 *debut, *fin; };
extern const struct binaire binaires[];

struct tss { u32 r0; u64 rsp[3]; u64 r1; u64 ist[7]; u64 r2; u16 r3, iomap; } __attribute__((packed));
static struct tss tss;
static u64 gdt[7] = { 0, 0x00AF9A000000FFFF, 0x00CF92000000FFFF, 0x00AFFA000000FFFF, 0x00CFF2000000FFFF, 0, 0 };
struct porte { u16 bas, sel; u8 ist, type; u16 milieu; u32 haut, zero; };
static struct porte idt[256];
void tss_pile(u64 sp) { tss.rsp[0] = sp; }
