/* Informations Multiboot : la memoire libre et le tampon d'image. Le chargeur les place n'importe ou
   en memoire : elles sont recopiees avant que l'allocateur ne s'en serve. */
#define RAM_MAX 0x3F000000UL        /* au-dela : la fenetre des registres (dev/pci.c) */
#define NZONES 64

static struct { u64 debut, fin; } zones[NZONES];
static int nzones;

static u32 mot_(const u8 *p) { return *(const u32 *)p; }

static void amorce_lit(u32 magie, const u32 *mbi)
{
    if (magie != 0x2BADB002) { zones[0].debut = 0x100000; zones[0].fin = 64UL << 20; nzones = 1; return; }
    if (mbi[0] & 1u << 6) {
        const u8 *p = (const u8 *)(u64)mbi[12], *fin = p + mbi[11];
        for (; p < fin && nzones < NZONES; p += mot_(p) + 4) {
            u64 debut = *(const u64 *)(p + 4), taille = *(const u64 *)(p + 12);
            if (mot_(p + 20) != 1) continue;            /* seulement la memoire libre */
            u64 f = debut + taille;
            if (debut < 0x100000) debut = 0x100000;
            if (f > RAM_MAX) f = RAM_MAX;
            if (debut < f) zones[nzones].debut = debut, zones[nzones++].fin = f;
        }
    } else if (mbi[0] & 1) {
        u64 f = 0x100000 + (u64)mbi[2] * 1024;
        zones[0].debut = 0x100000; zones[0].fin = f > RAM_MAX ? RAM_MAX : f; nzones = 1;
    }
    if (mbi[0] & 1u << 12) {
        const u8 *t = (const u8 *)mbi + 88;
        if (t[21] == 1)                                 /* image en couleurs directes, pas du texte */
            ecran_graphique(*(const u64 *)t, mot_(t + 8), mot_(t + 12), mot_(t + 16), t[20]);
    }
}

/* rend a l'allocateur la memoire libre, sans le noyau ni le premier Mo */
static void amorce_memoire(void)
{
    u64 noyau_debut = 0x1000000UL, noyau_fin = ((u64)fin_noyau + PAGE - 1) & ~(PAGE - 1);
    for (int i = 0; i < nzones; i++) {
        u64 d = zones[i].debut, f = zones[i].fin;
        if (d < noyau_debut) {
            u64 g = f < noyau_debut ? f : noyau_debut;
            if (g - d >= 2 * PAGE) mm_init(d, g);
        }
        if (f > noyau_fin) {
            u64 g = d > noyau_fin ? d : noyau_fin;
            if (f - g >= 2 * PAGE) mm_init(g, f);
        }
    }
}
