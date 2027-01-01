/* Son "High Definition Audio" (specification Intel HDA 1.0a) : meme /dev/son que l'AC97.
   Les verbes passent par les anneaux CORB/RIRB ; chaque sortie du codec (ligne, haut-parleur, casque)
   est reliee a un convertisseur. Limites : le premier codec analogique, pas de detection des prises,
   pas d'enregistrement ; les controleurs NVIDIA (son HDMI) sont ignores. Inclus par dev/son.c. */
#define HDA_BLOCS 16
#define HDA_SILENCE 2                   /* blocs muets apres le son : le flux reboucle jusqu'a l'arret */
#define HDA_ETIQUETTE 1

struct hda_desc { u64 adr; u32 longueur, fin; };
static struct hda_desc hda_liste[HDA_BLOCS + HDA_SILENCE] __attribute__((aligned(128)));
static u8 hda_muet[BLOC] __attribute__((aligned(128)));
static u32 *corb;
static u64 *rirb;
static volatile u8 *hda, *flux;
static u32 codec, rirb_lu;
static int sorties, convertisseur[8], nb_convertisseurs;

static u32 h32(u32 o) { return *(volatile u32 *)(hda + o); }
static u16 h16(u32 o) { return *(volatile u16 *)(hda + o); }
static void e32(volatile u8 *b, u32 o, u32 v) { *(volatile u32 *)(b + o) = v; }
static void e16(volatile u8 *b, u32 o, u16 v) { *(volatile u16 *)(b + o) = v; }
static void pause_us(u32 us) { while (us--) inb(0x80); }

/* envoie un verbe au codec et rend sa reponse, ou ~0 */
static u32 verbe(u32 noeud, u32 code)
{
    u32 w = (h16(0x48) + 1) & 255;
    corb[w] = codec << 28 | noeud << 20 | code;
    barriere();
    e16(hda, 0x48, w);
    for (int i = 0; i < 100000; i++) {
        if ((h16(0x58) & 255) != rirb_lu) {
            rirb_lu = (rirb_lu + 1) & 255;
            barriere();
            u32 r = (u32)((volatile u64 *)rirb)[rirb_lu];
            hda[0x5D] = 5;
            return r;
        }
        pause_us(1);
    }
    return ~0u;
}
static u32 parametre(u32 noeud, u32 p) { return verbe(noeud, 0xF0000 | p); }

static int liaisons(u32 noeud, u8 *vers, int max)
{
    u32 l = parametre(noeud, 0x0E), n = l & 0x7F, largeur = l & 0x80 ? 16 : 8, par = 32 / largeur, nb_l = 0;
    u32 precedent = 0;
    for (u32 i = 0; i < n && n <= 32; i++) {
        u32 mot = verbe(noeud, 0xF0200 | (i - i % par)) >> (i % par * largeur) & ((1u << largeur) - 1);
        u32 id = mot & ((1u << (largeur - 1)) - 1);
        u32 de = mot >> (largeur - 1) && precedent ? precedent + 1 : id;      /* plage de noeuds */
        for (u32 k = de; k <= id && (int)nb_l < max; k++) vers[nb_l++] = k;
        precedent = id;
    }
    return nb_l;
}

/* ouvre l'amplificateur d'un noeud a 0 dB ; entree < 0 : celui de sortie */
static void ouvre_ampli(u32 groupe, u32 noeud, int entree)
{
    u32 capacites = parametre(noeud, 0x09), p = entree < 0 ? 0x12 : 0x0D;
    if (!(capacites & (entree < 0 ? 4 : 2))) return;
    u32 ampli = parametre(capacites & 8 ? noeud : groupe, p);
    u32 reglage = (entree < 0 ? 0xB000 : 0x7000 | entree << 8) | (ampli & 0x7F);
    verbe(noeud, 0x30000 | reglage);
}

/* cherche un convertisseur en remontant depuis noeud, et ouvre le chemin trouve */
static u32 chemin(u32 groupe, u32 noeud, int profondeur)
{
    u32 type = parametre(noeud, 0x09) >> 20 & 15;
    verbe(noeud, 0x70500);                                /* alimente */
    if (type == 0) { ouvre_ampli(groupe, noeud, -1); return noeud; }
    if (profondeur > 4) return 0;
    u8 vers[32];
    int n = liaisons(noeud, vers, 32);
    for (int i = 0; i < n; i++) {
        u32 d = chemin(groupe, vers[i], profondeur + 1);
        if (!d) continue;
        if (type != 2 && n > 1) verbe(noeud, 0x70100 | i);
        if (type != 4) ouvre_ampli(groupe, noeud, type == 2 ? i : 0);
        ouvre_ampli(groupe, noeud, -1);
        return d;
    }
    return 0;
}

static void sortie_codec(u32 groupe)
{
    u32 n = parametre(groupe, 0x04), premier = n >> 16 & 255;
    verbe(groupe, 0x70500);
    pause_us(10000);
    for (u32 noeud = premier; noeud < premier + (n & 255); noeud++) {
        if ((parametre(noeud, 0x09) >> 20 & 15) != 4 || !(parametre(noeud, 0x0C) & 0x10)) continue;
        u32 config = verbe(noeud, 0xF1C00), role = config >> 20 & 15;
        if (config >> 30 == 1 || role > 2) continue;      /* rien de cable, ou ni ligne ni casque */
        u32 d = chemin(groupe, noeud, 0);
        if (!d) continue;
        verbe(noeud, 0x70700 | (role == 2 ? 0xC0 : 0x40));
        if (parametre(noeud, 0x0C) & 1u << 16) verbe(noeud, 0x70C02);        /* amplificateur externe */
        sorties++;
        int deja = 0;
        for (int i = 0; i < nb_convertisseurs; i++) deja |= convertisseur[i] == (int)d;
        if (!deja && nb_convertisseurs < 8) convertisseur[nb_convertisseurs++] = d;
    }
    for (int i = 0; i < nb_convertisseurs; i++) {
        verbe(convertisseur[i], 0x70600 | HDA_ETIQUETTE << 4);
        verbe(convertisseur[i], 0x20000 | 0x0011);        /* 48 000 Hz, 16 bits, 2 voies */
    }
}

static int choix_hda(const struct pci *p) { return p->classe == 0x040300 && p->vendeur != 0x10DE; }
static int sonde_hda(void)
{
    struct pci p;
    if (pci_trouve(choix_hda, &p)) return -ENODEV;
    pci_active(&p);
    u64 base = pci_lit(&p, 0x10) & ~0xFu;
    if ((pci_lit(&p, 0x10) & 6) == 4) base |= (u64)pci_lit(&p, 0x14) << 32;
    if (!(hda = mmio(base, 0x4000))) return -ENODEV;
    e32(hda, 0x08, h32(0x08) & ~1u);                      /* remise a zero du controleur */
    for (int i = 0; i < 100000 && (h32(0x08) & 1); i++) pause_us(1);
    pause_us(1000);
    e32(hda, 0x08, h32(0x08) | 1);
    for (int i = 0; i < 100000 && !(h32(0x08) & 1); i++) pause_us(1);
    pause_us(10000);                                      /* le temps que les codecs s'annoncent */
    u16 presents = h16(0x0E);
    if (!(h32(0x08) & 1) || !presents) return -ENODEV;

    corb = page_alloc(); rirb = page_alloc();
    if (!corb || !rirb) return -ENOMEM;
    hda[0x4C] = 0; hda[0x5C] = 0;
    e32(hda, 0x40, (u32)(u64)corb); e32(hda, 0x44, (u64)corb >> 32);
    e32(hda, 0x50, (u32)(u64)rirb); e32(hda, 0x54, (u64)rirb >> 32);
    hda[0x4E] = 2; hda[0x5E] = 2;                         /* 256 entrees */
    e16(hda, 0x4A, 0x8000); pause_us(10); e16(hda, 0x4A, 0);
    e16(hda, 0x48, 0);
    e16(hda, 0x58, 0x8000);
    e16(hda, 0x5A, 1);
    hda[0x4C] = 2; hda[0x5C] = 3;      /* bit 0 : "reponse recue" est note ; INTCTL reste nul, sans interruption */
    rirb_lu = 0;

    for (codec = 0; codec < 15 && !sorties; codec++) {
        if (!(presents >> codec & 1)) continue;
        u32 n = parametre(0, 0x04), premier = n >> 16 & 255;
        for (u32 g = premier; n != ~0u && g < premier + (n & 255) && !sorties; g++)
            if ((parametre(g, 0x05) & 255) == 1) sortie_codec(g);
    }
    if (!sorties) return -ENODEV;
    flux = hda + 0x80 + 0x20 * (h16(0x00) >> 8 & 15);     /* premier flux de sortie */
    return 0;
}

static void arrete_hda(void)
{
    flux[0] &= ~2;
    for (int i = 0; i < 10000 && (flux[0] & 2); i++) pause_us(1);
    flux[0] = 1;                                          /* remise a zero du flux */
    for (int i = 0; i < 10000 && !(flux[0] & 1); i++) pause_us(1);
    flux[0] = 0;
    for (int i = 0; i < 10000 && (flux[0] & 1); i++) pause_us(1);
}

/* joue les n octets deja ranges dans tampons ; 0, ou une erreur */
static long joue_hda(u64 n)
{
    arrete_hda();
    int blocs = 0;
    for (u64 fait = 0; fait < n; fait += BLOC, blocs++)
        hda_liste[blocs] = (struct hda_desc){ (u64)tampons[blocs], n - fait < BLOC ? n - fait : BLOC, 0 };
    hda_liste[blocs - 1].fin = 1;                         /* signale la fin du son */
    for (int i = 0; i < HDA_SILENCE; i++) hda_liste[blocs++] = (struct hda_desc){ (u64)hda_muet, BLOC, 0 };
    barriere();
    flux[2] = HDA_ETIQUETTE << 4;
    flux[3] = 0x1C;
    e32(flux, 0x08, n + HDA_SILENCE * BLOC);
    e16(flux, 0x0C, blocs - 1);
    e16(flux, 0x12, 0x0011);
    e32(flux, 0x18, (u32)(u64)hda_liste); e32(flux, 0x1C, (u64)hda_liste >> 32);
    flux[0] = 2;
    u64 limite = tics + 3 * HZ;
    long r = 0;
    while (!(flux[3] & 4)) {
        if (tics > limite) { r = -EIO; break; }
        moi->reveil = tics + 1;
        int interrompu = dormir(&occupe);
        moi->reveil = 0;
        if (interrompu) { r = -EINTR; break; }
    }
    arrete_hda();
    return r;
}
