static void operation_simple(u16 ins)
{
    int op = (ins >> 6) & 077, oct = ins >> 15;
    u16 m = oct ? 0xFF : 0xFFFF, s = oct ? 0x80 : 0x8000;
    u32 l = lieu(ins & 077, oct);
    u16 d = op == 050 ? 0 : lit(l, oct), v = d;
    int c;
    switch (op) {
    case 050: v = 0; C = V = 0; break;                                  /* CLR */
    case 051: v = ~d & m; C = 1; V = 0; break;                          /* COM */
    case 052: v = (d + 1) & m; V = v == s; break;                       /* INC */
    case 053: v = (d - 1) & m; V = d == s; break;                       /* DEC */
    case 054: v = -d & m; C = v != 0; V = v == s; break;                /* NEG */
    case 055: v = (d + C) & m; V = C && d == s - 1; C = C && d == m; break;   /* ADC */
    case 056: v = (d - C) & m; V = d == s; C = C && d == 0; break;      /* SBC */
    case 057: nz(d, oct); C = V = 0; return;                            /* TST */
    case 060: c = d & 1; v = (d >> 1) | (C ? s : 0); C = c; V = !!(v & s) ^ C; break;   /* ROR */
    case 061: c = !!(d & s); v = ((d << 1) | C) & m; C = c; V = !!(v & s) ^ C; break;   /* ROL */
    case 062: C = d & 1; v = (d >> 1) | (d & s); V = !!(v & s) ^ C; break;              /* ASR */
    case 063: C = !!(d & s); v = (d << 1) & m; V = !!(v & s) ^ C; break;                /* ASL */
    default: longjmp(faute, V7_SIGILL);
    }
    nz(v, oct);
    ecrit(l, oct, v);
}
