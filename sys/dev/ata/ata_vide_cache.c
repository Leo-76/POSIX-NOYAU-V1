void ata_vide_cache(void) { if (!attend(0)) { outb(ETAT, 0xE7); delai(); attend(0); } }
