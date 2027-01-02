/* Cle ou disque USB (classe de stockage, transport "bulk only", commandes SCSI transparentes) :
   /dev/cle, par octets. Une commande a la fois, attente active, une page par transfert.
   Limites : la premiere cle presente au demarrage, blocs de 512 octets, moins de 2 To ;
   pas de reprise apres une erreur de transport. Inclus par dev/usb.c. */
#define BLOC_CLE 512

static struct appareil *cle;
static u64 blocs_cle;
static u8 *page_cle;
static u32 etiquette;

/* un transfert sur un point "bulk" ; rend 0 si la cle l'a accepte */
static int bulk(struct appareil *d, struct anneau *a, int dci, const void *p, u32 n)
{
    struct trb e;
    hc = d->ctrl;
    pousse(a, (u64)p, n, 1u << 10 | 1u << 5);
    hc->cloches[d->slot] = dci;
    for (int essai = 0; essai < 20; essai++) {            /* une cle peut mettre plusieurs secondes */
        while (evenement(&e)) {
            if ((e.commande >> 10 & 63) == 32 && (int)(e.commande >> 24) == d->slot && (int)(e.commande >> 16 & 31) == dci) {
                u32 code = e.statut >> 24;
                return code == 1 || code == 13 ? 0 : -1;
            }
            traite(&e);                                   /* une frappe arrivee entre-temps */
        }
        for (u32 i = 0; i < 500000; i++) {
            if ((hc->evenements[hc->ev_i].commande & 1) == hc->ev_cycle) break;
            attente(1);
        }
    }
    return -1;
}

/* enveloppe de commande, donnees, puis etat ; sens : 1 lecture, 0 ecriture */
static int scsi(const u8 *commande_scsi, int longueur, void *donnees, u32 n, int lecture)
{
    u8 *cbw = cle->tampon, *csw = cle->tampon + 64;
    memset(cbw, 0, 31);
    memcpy(cbw, "USBC", 4);
    etiquette++;
    memcpy(cbw + 4, &etiquette, 4);
    memcpy(cbw + 8, &n, 4);
    cbw[12] = lecture ? 0x80 : 0;
    cbw[14] = longueur;
    memcpy(cbw + 15, commande_scsi, longueur);
    if (bulk(cle, &cle->sortie, cle->dci_sortie, cbw, 31)) return -1;
    if (n && bulk(cle, lecture ? &cle->entree : &cle->sortie, lecture ? cle->dci : cle->dci_sortie, donnees, n)) return -1;
    if (bulk(cle, &cle->entree, cle->dci, csw, 13)) return -1;
    return memcmp(csw, "USBS", 4) || memcmp(csw + 4, &etiquette, 4) || csw[12] ? -1 : 0;
}

static u32 gros_boutiste(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static int blocs_scsi(u8 code, u64 lba, u32 n, int lecture)
{
    u8 c[10] = { code, 0, lba >> 24, lba >> 16, lba >> 8, lba, 0, n >> 8, n, 0 };
    return scsi(c, 10, page_cle, n * BLOC_CLE, lecture);
}

static int sonde_cle(void)
{
    for (int i = 0; i < nb && !cle; i++) if (appareils[i].type == 4) cle = &appareils[i];
    if (!cle || !(page_cle = page_alloc())) return -ENODEV;
    static const u8 pret[6] = { 0 }, raison[6] = { 0x03, 0, 0, 0, 18 }, capacite[10] = { 0x25 };
    int essai = 0;
    while (scsi(pret, 6, NULL, 0, 0)) {                   /* une cle s'annonce d'abord par une alerte */
        if (++essai == 10) return -EIO;
        scsi(raison, 6, page_cle, 18, 1);
        attente(100000);
    }
    if (scsi(capacite, 10, page_cle, 8, 1) || gros_boutiste(page_cle + 4) != BLOC_CLE) return -EIO;
    blocs_cle = (u64)gros_boutiste(page_cle) + 1;
    kprintf("[noyau] cle USB : %u Mo, /dev/cle\n", blocs_cle / 2048);
    return 0;
}

static long transfert_cle(struct file *f, u8 *u, u64 n, int ecriture)
{
    u64 fin = blocs_cle * BLOC_CLE, fait = 0;
    if (f->off >= fin) return ecriture && n ? -ENOSPC : 0;
    if (n > fin - f->off) n = fin - f->off;
    while (fait < n) {
        u64 lba = f->off / BLOC_CLE, dans = f->off % BLOC_CLE, k = PAGE - dans;
        if (k > n - fait) k = n - fait;
        u32 nombre_blocs = (dans + k + BLOC_CLE - 1) / BLOC_CLE;
        /* un bloc entame doit etre lu avant d'etre recrit */
        if ((!ecriture || dans || (dans + k) % BLOC_CLE) && blocs_scsi(0x28, lba, nombre_blocs, 1)) break;
        if (ecriture) {
            memcpy(page_cle + dans, u + fait, k);
            if (blocs_scsi(0x2A, lba, nombre_blocs, 0)) break;
        } else memcpy(u + fait, page_cle + dans, k);
        fait += k;
        f->off += k;
    }
    if (ecriture && fait) {
        static const u8 vide_cache[10] = { 0x35 };
        scsi(vide_cache, 10, NULL, 0, 0);                 /* certaines cles ne connaissent pas la commande */
    }
    return fait || !n ? (long)fait : -EIO;
}
static long lit_cle(struct file *f, u8 *u, u64 n) { return transfert_cle(f, u, n, 0); }
static long ecrit_cle(struct file *f, const u8 *u, u64 n) { return transfert_cle(f, (u8 *)u, n, 1); }
const struct pilote pilote_cle = { "/dev/cle", 0600, sonde_cle, lit_cle, ecrit_cle, NULL, 1 };
