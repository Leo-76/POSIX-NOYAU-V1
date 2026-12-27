void serie_irq(void) { while (serie && (inb(COM + 5) & 1)) tty_recoit(inb(COM)); }
