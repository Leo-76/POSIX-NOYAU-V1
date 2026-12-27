static int condition(u16 ins)
{
    switch (ins & 0xFF00) {
    case 0000400: return 1;              case 0001000: return !Z;
    case 0001400: return Z;              case 0002000: return N == V;
    case 0002400: return N != V;         case 0003000: return !Z && N == V;
    case 0003400: return Z || N != V;    case 0100000: return !N;
    case 0100400: return N;              case 0101000: return !C && !Z;
    case 0101400: return C || Z;         case 0102000: return !V;
    case 0102400: return V;              case 0103000: return !C;
    case 0103400: return C;
    default: return -1;                  /* pas un branchement */
    }
}

/* Exécute une instruction */
void cpu_pas(void)
{
    pc_instruction = r[7];
    u16 ins = suivant();
    int haut = (ins >> 12) & 7;

    if (haut >= 1 && haut <= 6) { operation_double(ins); return; }
    if ((ins & 0170000) == 0070000) { operation_etendue(ins); return; }
    if ((ins & 0170000) == 0170000) {       /* virgule flottante : seuls SETF/SETI/SETD/SETL */
        if (ins == 0170001 || ins == 0170002 || ins == 0170011 || ins == 0170012) return;
        longjmp(faute, V7_SIGILL);
    }
    int b = condition(ins);
    if (b >= 0) { if (b) r[7] += 2 * (int8_t)(ins & 0xFF); return; }
    if ((ins & 0177400) == 0104400) { appel_systeme(ins & 077); return; }   /* TRAP */
    if ((ins & 0177400) == 0104000) longjmp(faute, V7_SIGEMT);
    if ((ins & 0177000) == 0004000) {                                   /* JSR */
        u32 l = lieu(ins & 077, 0); int n = (ins >> 6) & 7;
        if (l & REG) longjmp(faute, V7_SIGILL);
        r[6] -= 2; ecrit(r[6], 0, r[n]); r[n] = r[7]; r[7] = (u16)l; return;
    }
    if ((ins & 0177700) == 0000100) {                                   /* JMP */
        u32 l = lieu(ins & 077, 0);
        if (l & REG) longjmp(faute, V7_SIGILL);
        r[7] = (u16)l; return;
    }
    if ((ins & 0177770) == 0000200) {                                   /* RTS */
        int n = ins & 7;
        r[7] = r[n]; r[n] = lit(r[6], 0); r[6] += 2; return;
    }
    if (ins >= 0000240 && ins <= 0000277) {                /* CLC, SEZ... */
        int v = !!(ins & 020);
        if (ins & 010) N = v;
        if (ins & 004) Z = v;
        if (ins & 002) V = v;
        if (ins & 001) C = v;
        return;
    }
    if (ins == 2 || ins == 6) {                                         /* RTI, RTT */
        r[7] = lit(r[6], 0); r[6] += 2;
        u16 p = lit(r[6], 0); r[6] += 2;
        N = !!(p & 8); Z = !!(p & 4); V = !!(p & 2); C = p & 1; return;
    }
    if ((ins & 0177700) == 0000300) {                                   /* SWAB */
        u32 l = lieu(ins & 077, 0); u16 v = lit(l, 0);
        v = v << 8 | v >> 8; nz(v & 0xFF, 1); V = C = 0; ecrit(l, 0, v); return;
    }
    if ((ins & 0177700) == 0006700) {                                   /* SXT */
        u32 l = lieu(ins & 077, 0); Z = !N; V = 0; ecrit(l, 0, N ? 0xFFFF : 0); return;
    }
    int op = (ins >> 6) & 0777;
    if (op >= 050 && op <= 063) { operation_simple(ins); return; }
    if (op >= 01050 && op <= 01063) { operation_simple(ins); return; }
    longjmp(faute, ins == 3 ? V7_SIGTRAP : ins == 4 ? V7_SIGIOT : V7_SIGILL);
}
