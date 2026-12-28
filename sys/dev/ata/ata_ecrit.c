int ata_ecrit(u32 lba, const void *s, int n)
{
    if (attend(0)) return -EIO;
    adresse(lba, n, 0x30);
    secteurs_ecrits += n;
    for (const u16 *p = s; n--;) {
        if (attend(1)) return -EIO;
        for (int i = 0; i < 256; i++) outw(DONNEES, *p++);
    }
    int r = attend(0);
    if (!r) entropie_evenement(ENTROPIE_DISQUE, (u8)lba);
    return r;
}
