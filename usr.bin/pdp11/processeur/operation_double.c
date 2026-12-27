static u16 suivant(void) { u16 v = lit(r[7] | ESP_I, 0); r[7] += 2; return v; }

/* ---------- modes d'adressage ---------- */
static u32 lieu(int champ, int oct)
{
    int mode = champ >> 3, n = champ & 7;
    int pas = (oct && n < 6) ? 1 : 2;
    u32 esp = n == 7 ? ESP_I : 0;          /* via R7 : on lit dans les instructions */
    u16 a;
    switch (mode) {
    case 0: return REG | n;                                          /* Rn      */
    case 1: return r[n] | esp;                                       /* (Rn)    */
    case 2: a = r[n]; r[n] += pas; return a | esp;                   /* (Rn)+   */
    case 3: a = r[n]; r[n] += 2; return lit(a | esp, 0);             /* @(Rn)+  */
    case 4: r[n] -= pas; return r[n] | esp;                          /* -(Rn)   */
    case 5: r[n] -= 2; return lit(r[n] | esp, 0);                    /* @-(Rn)  */
    case 6: a = suivant(); return (u16)(a + r[n]);                   /* X(Rn)   */
    default: a = suivant(); return lit((u16)(a + r[n]), 0);          /* @X(Rn)  */
    }
}

static void nz(u16 v, int oct) { N = !!(v & (oct ? 0x80 : 0x8000)); Z = !(v & (oct ? 0xFF : 0xFFFF)); }

/* décalage arithmétique de « bits » bits, de n positions (n < 0 : vers la droite) */
static u32 decale(u32 v, int n, int bits)
{
    u32 masque = bits == 32 ? 0xFFFFFFFFu : 0xFFFFu, signe = 1u << (bits - 1);
    V = 0; C = 0;
    for (; n > 0; n--) { C = !!(v & signe); u32 w = (v << 1) & masque; if ((w ^ v) & signe) V = 1; v = w; }
    for (; n < 0; n++) { C = v & 1; v = (v >> 1) | (v & signe); }
    N = !!(v & signe); Z = !v;
    return v;
}

static void operation_double(u16 ins)
{
    int op = (ins >> 12) & 7, oct = (ins >> 15) && op != 6;
    u16 m = oct ? 0xFF : 0xFFFF, s = oct ? 0x80 : 0x8000;
    u16 a = lit(lieu((ins >> 6) & 077, oct), oct);
    u32 ld = lieu(ins & 077, oct);
    u16 b, v;
    switch (op) {
    case 1:                                                     /* MOV */
        nz(a, oct); V = 0;
        if (oct && (ld & REG)) r[ld & 7] = (u16)(int8_t)a; else ecrit(ld, oct, a);
        return;
    case 2:                                                     /* CMP : a - b */
        b = lit(ld, oct); v = (a - b) & m;
        nz(v, oct); C = a < b; V = ((a ^ b) & s) && !((b ^ v) & s); return;
    case 3: v = a & lit(ld, oct); nz(v, oct); V = 0; return;    /* BIT */
    case 4: v = lit(ld, oct) & ~a & m; break;                   /* BIC */
    case 5: v = lit(ld, oct) | a; break;                        /* BIS */
    default:
        b = lit(ld, 0);
        if (ins >> 15) { v = b - a; C = b < a; V = ((a ^ b) & s) && !((a ^ v) & s); }   /* SUB */
        else           { v = a + b; C = (u32)a + b > 0xFFFF; V = !((a ^ b) & s) && ((a ^ v) & s); }  /* ADD */
        nz(v, 0); ecrit(ld, 0, v); return;
    }
    nz(v, oct); V = 0; ecrit(ld, oct, v);
}
