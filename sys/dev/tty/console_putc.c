/* Port serie absent (pas de COM1 : Parallels, VirtualBox, PC) : toute lecture rend 0xFF, "octet recu" compris */
static int serie;
static void serie_putc(u8 c)
{
    if (!serie) return;
    for (int i = 0; i < 100000 && !(inb(COM + 5) & 0x20); i++) { }
    outb(COM, c);
}
void console_putc(char c)
{
    if (c == '\n') { serie_putc('\r'); vga_putc('\r'); }
    serie_putc(c); vga_putc(c);
    if (c == '\n') ecran_rafraichit();
}
