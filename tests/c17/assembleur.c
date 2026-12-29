/* assembleur en ligne, forme GNU */
#include "verifie.h"
static long total;
struct p { int a; char b; };
static unsigned long appel_noyau(long n, long a1)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a1) : "rcx", "r11", "memory");
    return r;
}
static int ajoute(int a, int b) { int r; asm("movl %1, %0\n\taddl %2, %0" : "=&r"(r) : "r"(a), "r"(b) : "cc"); return r; }
static long somme(const long *t, long n)
{
    long s;
    __asm__("xorq %0, %0\n"
            "1:\n\t"
            "addq (%[t]), %0; addq $8, %[t]\n\t"
            "decq %[n]; jnz 1b"
            : "=&r"(s), [t] "+r"(t), [n] "+r"(n) : : "cc", "memory");
    return s;
}
int main(void)
{
    int x = 5, y = 7;
    VERIFIE(ajoute(x, y) == 12);
    __asm__ volatile("nop");
    __asm__("");
    asm("incl %0" : "+r"(x));
    VERIFIE(x == 6);
    asm("addl %1, %0" : "+m"(x) : "r"(y));
    VERIFIE(x == 13);
    asm("movl %2, %0; addl $1, %0" : "=r"(x) : "0"(x), "r"(y));
    VERIFIE(x == 8);
    asm("movl %1, %0" : "=r"(x) : "i"(sizeof(struct p) * 4));
    VERIFIE(x == 32);
    asm("movl $%c1, %0" : "=m"(x) : "n"(19));
    VERIFIE(x == 19);
    unsigned a = 1, b = 2, c, d;
    asm("xchgl %0, %1" : "+a"(a), "+d"(b));
    VERIFIE(a == 2 && b == 1);
    asm("movl $11, %%ecx; movl $12, %%ebx" : "=c"(c), "=b"(d));
    VERIFIE(c == 11 && d == 12);
    unsigned char o = 200; short s = -3; long l = 1;
    asm("addb $100, %0" : "+q"(o)); asm("negw %w0" : "+r"(s)); asm("shlq $40, %q0" : "+r"(l));
    VERIFIE(o == 44 && s == 3 && l == 1L << 40);
    long v[5] = { 1, 2, 3, 4, 5 };
    VERIFIE(somme(v, 5) == 15);
    struct p p = { 4, 'a' }, *pp = &p;
    asm("addl $1, %0" : "+m"(pp->a)); asm("movb $'z', %0" : "=m"(p.b));
    VERIFIE(p.a == 5 && p.b == 'z');
    asm("lock addq %1, %0" : "+m"(total) : "r"(9L) : "cc");
    asm("lock; incq total(%%rip)" : : : "memory", "cc");
    VERIFIE(total == 10);
    long pris = 1, ancien = 100;
    asm("lock xaddq %0, %1" : "+r"(ancien), "+m"(total));
    VERIFIE(ancien == 10 && total == 110 && pris == 1);
    /* rbx et r12 a r15 abimes : ils sont rendus a l'appelant */
    long w = 3;
    asm("xorq %%rbx, %%rbx; xorq %%r12, %%r12; xorq %%r15, %%r15; mfence" : : : "rbx", "r12", "r15");
    VERIFIE(w == 3);
    VERIFIE(appel_noyau(39, 0) > 0);          /* getpid */
    int k[3] = { 0 }, i = 0;
    asm("movl $5, %0" : "=r"(k[++i]));
    VERIFIE(i == 1 && k[1] == 5);
    return BILAN();
}
