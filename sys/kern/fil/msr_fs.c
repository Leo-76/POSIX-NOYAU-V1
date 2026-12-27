void msr_fs(u64 v)
{
    static u64 actuel;
    if (v == actuel) return;
    actuel = v;
    __asm__ volatile("wrmsr" :: "c"(0xC0000100), "a"((u32)v), "d"((u32)(v >> 32)));
}
