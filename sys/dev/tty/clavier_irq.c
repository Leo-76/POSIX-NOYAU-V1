void clavier_irq(void) { while (inb(0x64) & 1) touche(inb(0x60)); }
