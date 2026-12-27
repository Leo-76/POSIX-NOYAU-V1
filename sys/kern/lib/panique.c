void panique(const char *m)
{
    __asm__ volatile("cli");
    kprintf("\n*** PANIQUE du noyau : %s ***\n", m);
    for (;;) __asm__ volatile("hlt");
}
