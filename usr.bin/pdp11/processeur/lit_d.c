u16 r[8];
int N, Z, V, C;
u8 mem_i[65536], mem_d[65536];      /* instructions et données */
int separes;                        /* 1 : deux espaces distincts (magic 0411) */
u32 brk_haut, pile_bas;             /* zones de données valides */
jmp_buf faute;
u16 pc_instruction;

/* ---------- mémoire ---------- */
static void verifie(u16 a)
{
    if (a < brk_haut || a >= pile_bas) return;
    if (a >= (u16)(r[6] - 64)) { pile_bas = a & ~63u; return; }   /* la pile grandit */
    longjmp(faute, V7_SIGSEGV);
}
/* un « lieu » : un registre (REG), une adresse de l'espace I (ESP_I) ou de données */
#define REG   0x20000u
#define ESP_I 0x10000u
static u8 *octet_de(u32 l)
{
    if ((l & ESP_I) && separes) return &mem_i[l & 0xFFFF];
    verifie((u16)l);
    return &mem_d[l & 0xFFFF];
}
static u16 lit(u32 l, int oct)
{
    if (l & REG) return oct ? r[l & 7] & 0xFF : r[l & 7];
    if (oct) return *octet_de(l);
    if (l & 1) longjmp(faute, V7_SIGBUS);          /* mot à adresse impaire */
    u8 *p = octet_de(l);
    return p[0] | p[1] << 8;
}
static void ecrit(u32 l, int oct, u16 v)
{
    if (l & REG) { r[l & 7] = oct ? (r[l & 7] & 0xFF00) | (v & 0xFF) : v; return; }
    if (!oct && (l & 1)) longjmp(faute, V7_SIGBUS);
    u8 *p = octet_de(l);
    p[0] = (u8)v;
    if (!oct) p[1] = v >> 8;
}
u16 lit_d(u16 a) { return lit(a, 0); }
