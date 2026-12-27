int ata_lit(u32 lba, void *d, int n)
{
    if (attend(0)) return -EIO;
    adresse(lba, n, 0x20);
    for (u16 *p = d; n--;) {
        if (attend(1)) return -EIO;
        for (int i = 0; i < 256; i++) *p++ = inw(DONNEES);
    }
    entropie_evenement(ENTROPIE_DISQUE, (u8)lba);
    entropie_evenement(ENTROPIE_DISQUE, (u8)lba);
    return 0;
}
