void clavier_irq(void)
{
    while (inb(0x64) & 1) {
        u8 code = inb(0x60);
        entropie_evenement(ENTROPIE_CLAVIER, code);
        touche(code);
    }
}
