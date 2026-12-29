static void tty_neuf(struct tty *t)
{
    memset(t, 0, sizeof *t);
    t->tio.c_iflag = ICRNL; t->tio.c_oflag = OPOST; t->tio.c_lflag = ISIG | ICANON | ECHO | ECHOE;
    t->tio.c_cc[VINTR] = 3; t->tio.c_cc[VQUIT] = 28; t->tio.c_cc[VERASE] = 127; t->tio.c_cc[VKILL] = 21;
    t->tio.c_cc[VEOF] = 4; t->tio.c_cc[VSUSP] = 26; t->tio.c_cc[VMIN] = 1; t->tio.c_cc[VSTART] = 17; t->tio.c_cc[VSTOP] = 19;
    t->tio.c_cflag = CS8 | CREAD | CLOCAL; t->tio.c_lflag |= ECHOK; t->tio.c_ispeed = t->tio.c_ospeed = 115200;
    t->taille = (struct winsize){ 25, 80, 0, 0 };
}
void tty_init(void)
{
    outb(COM + 1, 0); outb(COM + 3, 0x80); outb(COM, 1); outb(COM + 1, 0);
    outb(COM + 3, 3); outb(COM + 2, 0xC7); outb(COM + 4, 0x0B); outb(COM + 1, 1);
    serie = inb(COM + 5) != 0xFF;
    vga_raz();
    tty_neuf(CONSOLE);
    CONSOLE->tio.c_oflag = OPOST | ONLCR;
}
