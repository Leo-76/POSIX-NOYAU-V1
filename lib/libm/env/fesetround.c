int fesetround(int r)
{
    if (r & ~0xc00) return -1;
    unsigned short c;
    __asm__ volatile("fnstcw %0" : "=m"(c));
    c = (c & ~0xc00) | r;
    __asm__ volatile("fldcw %0" :: "m"(c));
    pose_mxcsr((mxcsr() & ~0x6000u) | (unsigned)r << 3);
    return 0;
}
