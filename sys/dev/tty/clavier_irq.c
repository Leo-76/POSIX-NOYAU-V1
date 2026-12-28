void clavier_irq(void)
{
    u8 etat;
    while ((etat = inb(0x64)) != 0xFF && etat & 1) {   /* 0xFF : pas de controleur PS/2 */
        u8 code = inb(0x60);
        entropie_evenement(ENTROPIE_CLAVIER, code);
        touche(code);
    }
}
