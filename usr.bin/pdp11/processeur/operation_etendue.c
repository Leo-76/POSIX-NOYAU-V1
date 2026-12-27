/* Extension arithmétique : MUL DIV ASH ASHC XOR SOB (opcodes 07xxxx) */
static void operation_etendue(u16 ins)
{
    int op = (ins >> 9) & 7, n = (ins >> 6) & 7;
    if (op == 7) {                                                      /* SOB */
        if (--r[n]) r[7] -= 2 * (ins & 077);
        return;
    }
    u32 l = lieu(ins & 077, 0);
    if (op == 4) { u16 v = lit(l, 0) ^ r[n]; nz(v, 0); V = 0; ecrit(l, 0, v); return; }
    int16_t src = (int16_t)lit(l, 0);
    int nb = src & 077; if (nb & 040) nb -= 64;
    u32 paire = (u32)r[n] << 16 | r[n | 1];
    if (op == 0) {                                                      /* MUL */
        int32_t p = (int32_t)(int16_t)r[n] * src;
        r[n] = p >> 16; r[n | 1] = (u16)p;
        N = p < 0; Z = !p; V = 0; C = p < -32768 || p > 32767;
    } else if (op == 1) {                                               /* DIV */
        int32_t a = (int32_t)paire;
        if (!src) { V = C = 1; return; }
        if (a == INT32_MIN && src == -1) { V = 1; C = 0; return; }
        int32_t q = a / src;
        if (q > 32767 || q < -32768) { V = 1; C = 0; return; }
        r[n] = (u16)q; r[n | 1] = (u16)(a % src);
        N = q < 0; Z = !q; V = C = 0;
    } else if (op == 2) {                                               /* ASH */
        r[n] = (u16)decale(r[n], nb, 16);
    } else if (op == 3) {                                               /* ASHC */
        u32 v = decale(paire, nb, 32);
        r[n] = v >> 16; r[n | 1] = (u16)v;
    } else
        longjmp(faute, V7_SIGILL);
}
