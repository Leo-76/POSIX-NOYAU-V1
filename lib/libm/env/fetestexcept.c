const fenv_t __fenv_depart = { { 0x037f, 0, 0, 0, 0xffff }, 0x1f80 };
static unsigned mxcsr(void) { unsigned m; __asm__ volatile("stmxcsr %0" : "=m"(m)); return m; }
static void pose_mxcsr(unsigned m) { __asm__ volatile("ldmxcsr %0" :: "m"(m)); }
static void env_x87(unsigned short *e) { __asm__ volatile("fnstenv %0; fldenv %0" : "+m"(*(unsigned short (*)[14])e)); }
static void pose_x87(const unsigned short *e) { __asm__ volatile("fldenv %0" :: "m"(*(const unsigned short (*)[14])e)); }

int fetestexcept(int x)
{
    unsigned short s;
    __asm__ volatile("fnstsw %0" : "=a"(s));
    return (s | mxcsr()) & x & FE_ALL_EXCEPT;
}
