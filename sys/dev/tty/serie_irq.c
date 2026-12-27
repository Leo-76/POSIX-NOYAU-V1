void serie_irq(void)
{
    int recu = -1;              /* un seul evenement par passage, meme pour une rafale */
    while (serie && (inb(COM + 5) & 1)) tty_recoit(recu = inb(COM));
    if (recu >= 0) entropie_evenement(ENTROPIE_SERIE, recu);
}
