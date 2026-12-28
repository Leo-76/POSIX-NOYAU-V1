static void porte(int n, u64 h, int dpl)
{
    idt[n] = (struct porte){ h & 0xFFFF, 0x08, 0, 0x8E | (dpl << 5), (h >> 16) & 0xFFFF, h >> 32, 0 };
}
static void tables_init(void)
{
    u64 b = (u64)&tss;
    tss.iomap = sizeof tss;
    gdt[5] = (sizeof tss - 1) | ((b & 0xFFFFFF) << 16) | (0x89UL << 40) | (((b >> 24) & 0xFF) << 56);
    gdt[6] = b >> 32;
    struct { u16 l; u64 a; } __attribute__((packed)) g = { sizeof gdt - 1, (u64)gdt }, i = { sizeof idt - 1, (u64)idt };
    for (int n = 0; n < 48; n++) porte(n, vecteurs[n], 0);
    porte(3, vecteurs[3], 3);          /* int3 : les points d'arret d'adb */
    porte(128, vecteurs[48], 3);
    __asm__ volatile("lgdt %0; lidt %1; ltr %w2" :: "m"(g), "m"(i), "r"((u16)0x28));
}
static void pic_pit_init(void)
{
    outb(0x20, 0x11); outb(0xA0, 0x11); outb(0x21, 32); outb(0xA1, 40);
    outb(0x21, 4); outb(0xA1, 2); outb(0x21, 1); outb(0xA1, 1);
    outb(0x21, ~0x13); outb(0xA1, 0xFF);                 /* IRQ 0 (horloge), 1 (clavier), 4 (serie) */
    u16 d = 1193182 / HZ;
    outb(0x43, 0x36); outb(0x40, d & 255); outb(0x40, d >> 8);
    /* Un octet arrive avant ce point (relachement d'Entree apres le menu) resterait dans le
       controleur, qui ne signalerait plus aucune touche : on vide les tampons. */
    clavier_irq(); serie_irq();
}
static u8 cmos(u8 r) { outb(0x70, r); return inb(0x71); }
static int bcd(u8 v) { return (v >> 4) * 10 + (v & 15); }
time_t horloge_rtc(void)
{
    while (cmos(10) & 0x80) { }
    int s = bcd(cmos(0)), mi = bcd(cmos(2)), h = bcd(cmos(4)), j = bcd(cmos(7)), mo = bcd(cmos(8)), a = 2000 + bcd(cmos(9));
    /* jours depuis 1970 (calendrier gregorien) */
    int y = a - (mo <= 2), era = y / 400, yoe = y - era * 400;
    int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + j - 1;
    long jours = era * 146097L + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    return jours * 86400 + h * 3600 + mi * 60 + s;
}
