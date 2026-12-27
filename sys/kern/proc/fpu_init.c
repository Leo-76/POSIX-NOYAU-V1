/* active x87 et SSE, et releve l'etat de depart donne a tout programme */
u8 fpu_neuf[512] __attribute__((aligned(16)));
void fpu_init(void)
{
    u64 cr0, cr4; u32 mxcsr = 0x1F80;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 = (cr0 & ~((u64)(1 << 2) | (1 << 3))) | (1 << 1) | (1 << 5);      /* ni EM ni TS ; MP et NE */
    __asm__ volatile("mov %0, %%cr0" :: "r"(cr0));
    __asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= (1 << 9) | (1 << 10);                                       /* OSFXSR, OSXMMEXCPT */
    __asm__ volatile("mov %0, %%cr4" :: "r"(cr4));
    __asm__ volatile("fninit; ldmxcsr %0" :: "m"(mxcsr));
    fpu_garde(fpu_neuf);
}
