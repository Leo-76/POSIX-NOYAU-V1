/* Port serie absent (pas de COM1 : Parallels, VirtualBox, PC) : toute lecture rend 0xFF, "octet recu" compris */
static int serie;
static void serie_putc(u8 c)
{
    if (!serie) return;
    for (int i = 0; i < 100000 && !(inb(COM + 5) & 0x20); i++) { }
    outb(COM, c);
}
/* sans traduction : la sortie des programmes, traitee selon c_oflag (voir emet) */
static void console_brut(u8 c) { serie_putc(c); vga_putc(c); }
int console_serie_seule;         /* menu : journal du demarrage sur le port serie seul */
void console_putc(char c)
{
    if (c == '\n') { serie_putc('\r'); if (!console_serie_seule) vga_putc('\r'); }
    serie_putc(c);
    if (!console_serie_seule) vga_putc(c);
}
