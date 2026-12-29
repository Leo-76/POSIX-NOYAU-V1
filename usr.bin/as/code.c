/* le codage des instructions */
#include "as.h"

/* prefixes, REX, code operation, puis ModRM/SIB/deplacement. taille : 1, 2, 4 ou 8 ; prefixe : 0, 0x66, 0xF2 ou 0xF3.
   reg : registre ou extension du champ reg ; reg_octet : ce champ est un registre de 8 bits ; suite : octets apres le deplacement */
static int champ_haut;                       /* le champ reg est %ah..%bh : pas de REX */
static void modrm(int prefixe, int taille, const unsigned char *code, int ncode, int reg, int reg_octet, const Operande *rm, int suite)
{
    int rex = 0, forcer = 0;
    if (taille == 2) octet(0x66);
    if (prefixe) octet(prefixe);
    if (taille == 8) rex |= 8;
    if (reg >= 8) rex |= 4;
    if (reg_octet && !champ_haut && reg >= 4 && reg < 8) forcer = 1;
    if (rm->genre == O_MEM) {
        if (rm->index >= 8) rex |= 2;
        if (rm->base >= 8) rex |= 1;
    } else {
        if (rm->reg >= 8) rex |= 1;
        if (rm->genre == O_REG && rm->taille == 1 && !rm->haut && rm->reg >= 4 && rm->reg < 8) forcer = 1;
    }
    if ((rex || forcer) && (champ_haut || (rm->genre == O_REG && rm->haut))) erreur("%ah, %bh, %ch, %dh sont impossibles avec ce registre", NULL);
    if (rex || forcer) octet(0x40 | rex);
    for (int i = 0; i < ncode; i++) octet(code[i]);
    int r = (reg & 7) << 3;
    if (rm->genre != O_MEM) { octet(0xC0 | r | (rm->reg & 7)); return; }
    if (rm->rip) {
        octet(r | 5);
        if (rm->e.sym >= 0) { relocation(R_PC32, rm->e.sym, rm->e.n - 4 - suite); valeur_n(0, 4); }
        else valeur_n(rm->e.n, 4);
        return;
    }
    int echelle = rm->echelle == 1 ? 0 : rm->echelle == 2 ? 1 : rm->echelle == 4 ? 2 : rm->echelle == 8 ? 3 : -1;
    if (echelle < 0) erreur("echelle 1, 2, 4 ou 8", NULL);
    int index = rm->index < 0 ? 4 : rm->index & 7;
    if (rm->base < 0) {                                   /* adresse absolue, avec ou sans index */
        octet(r | 4);
        octet(echelle << 6 | index << 3 | 5);
        if (rm->e.sym >= 0) { relocation(R_32S, rm->e.sym, rm->e.n); valeur_n(0, 4); }
        else valeur_n(rm->e.n, 4);
        return;
    }
    int mod = rm->e.sym >= 0 ? 2 : !rm->e.n && (rm->base & 7) != 5 ? 0 : rm->e.n >= -128 && rm->e.n <= 127 ? 1 : 2;
    int sib = rm->index >= 0 || (rm->base & 7) == 4;
    octet(mod << 6 | r | (sib ? 4 : rm->base & 7));
    if (sib) octet(echelle << 6 | index << 3 | (rm->base & 7));
    if (mod == 1) valeur_n(rm->e.n, 1);
    else if (mod == 2) {
        if (rm->e.sym >= 0) { relocation(R_32S, rm->e.sym, rm->e.n); valeur_n(0, 4); }
        else valeur_n(rm->e.n, 4);
    }
}
static void un(int taille, int code, int reg, int reg_octet, const Operande *rm, int suite)
{
    unsigned char c = code;
    modrm(0, taille, &c, 1, reg, reg_octet, rm, suite);
}
static void deux(int prefixe, int taille, int code, int reg, int reg_octet, const Operande *rm)
{
    unsigned char c[2] = { 0x0F, code };
    modrm(prefixe, taille, c, 2, reg, reg_octet, rm, 0);
}
/* un immediat de n octets, eventuellement une adresse */
static void immediat(const Operande *o, int n)
{
    if (o->e.sym >= 0) {
        if (n < 4) erreur("adresse trop grande pour la place", NULL);
        relocation(n == 8 ? R_64 : R_32S, o->e.sym, o->e.n);
        valeur_n(0, n);
    } else valeur_n(o->e.n, n);
}
static int court(const Operande *o) { return o->e.sym < 0 && o->e.n >= -128 && o->e.n <= 127; }
/* l'instruction avec un registre dans le code (B8+r, 50+r...) */
static void dans_code(int taille, int base, const Operande *r)
{
    if (taille == 2) octet(0x66);
    int rex = (taille == 8 ? 8 : 0) | (r->reg >= 8);
    if (rex || (taille == 1 && r->reg >= 4 && !r->haut)) octet(0x40 | rex);
    octet(base + (r->reg & 7));
}
static const char *const conditions[][3] = {
    { "o" }, { "no" }, { "b", "c", "nae" }, { "ae", "nb", "nc" }, { "e", "z" }, { "ne", "nz" }, { "be", "na" }, { "a", "nbe" },
    { "s" }, { "ns" }, { "p", "pe" }, { "np", "po" }, { "l", "nge" }, { "ge", "nl" }, { "le", "ng" }, { "g", "nle" } };
static int condition(const char *s)
{
    for (int i = 0; i < 16; i++)
        for (int k = 0; k < 3 && conditions[i][k]; k++)
            if (!strcmp(s, conditions[i][k])) return i;
    return -1;
}
static int rang(const char *s, const char *const *liste)
{
    for (int i = 0; liste[i]; i++) if (!strcmp(s, liste[i])) return i;
    return -1;
}
static const char *const simples[] = { "ret", "leave", "syscall", "nop", "hlt", "cld", "std", "int3", "ud2", "cqo", "cqto", "cdq", "cltd",
    "cwtd", "cdqe", "cltq", "mfence", "lfence", "sfence", "movsb", "movsw", "movsl", "movsq", "stosb", "stosw", "stosl", "stosq", "cli", "sti", "pause", "cpuid", "rdtsc", NULL };
static const char *const codes_simples[] = { "\xC3", "\xC9", "\x0F\x05", "\x90", "\xF4", "\xFC", "\xFD", "\xCC", "\x0F\x0B", "\x48\x99", "\x48\x99",
    "\x99", "\x99", "\x66\x99", "\x48\x98", "\x48\x98", "\x0F\xAE\xF0", "\x0F\xAE\xE8", "\x0F\xAE\xF8", "\xA4", "\x66\xA5", "\xA5", "\x48\xA5", "\xAA", "\x66\xAB", "\xAB", "\x48\xAB",
    "\xFA", "\xFB", "\xF3\x90", "\x0F\xA2", "\x0F\x31" };
static const char *const alu[] = { "add", "or", "adc", "sbb", "and", "sub", "xor", "cmp", NULL };
static const char *const unaires[] = { "inc", "dec", "not", "neg", "mul", "imul", "div", "idiv", NULL };
static const char *const decalages[] = { "rol", "ror", "rcl", "rcr", "shl", "shr", "sal", "sar", NULL };
static const char *const autres[] = { "mov", "test", "lea", "push", "pop", "xchg", NULL };

/* la base du mnemonique et la taille donnee par son suffixe (0 : aucun) */
static int connu(const char *m)
{
    return rang(m, alu) >= 0 || rang(m, unaires) >= 0 || rang(m, decalages) >= 0 || rang(m, autres) >= 0;
}
static int entiers(const char *m, int suffixe, Operande *op, int n)
{
    Operande *s = &op[0], *d = &op[n ? n - 1 : 0];
    int t = suffixe, i;
    int decale = rang(m, decalages);
    if (!t && n && d->genre == O_REG) t = d->taille;
    if (!t && n == 2 && s->genre == O_REG && decale < 0) t = s->taille;
    if (!strcmp(m, "push") || !strcmp(m, "pop")) {
        int pop = m[1] == 'o';
        if (n != 1) return 0;
        if (s->genre == O_REG) { if (s->taille != 8 && s->taille != 2) return 0; dans_code(s->taille == 2 ? 2 : 4, pop ? 0x58 : 0x50, s); return 1; }
        if (s->genre == O_MEM) { un(4, pop ? 0x8F : 0xFF, pop ? 0 : 6, 0, s, 0); return 1; }
        if (pop) return 0;
        if (court(s)) octet(0x6A), valeur_n(s->e.n, 1);
        else octet(0x68), immediat(s, 4);
        return 1;
    }
    if (!t) erreur("taille inconnue : ajouter le suffixe b, w, l ou q", m);
    int large = t != 1;
    champ_haut = n == 2 && ((s->genre == O_REG && s->haut) || (d->genre == O_REG && d->haut));
    if ((i = rang(m, alu)) >= 0) {
        if (n != 2) return 0;
        if (s->genre == O_IMM) {
            if (large && court(s)) { un(t, 0x83, i, 0, d, 1); valeur_n(s->e.n, 1); }
            else { int k = t == 8 ? 4 : t; un(t, large ? 0x81 : 0x80, i, 0, d, k); immediat(s, k); }
        } else if (s->genre == O_REG) un(t, i * 8 + large, s->reg, t == 1, d, 0);
        else if (d->genre == O_REG) un(t, i * 8 + 2 + large, d->reg, t == 1, s, 0);
        else return 0;
        return 1;
    }
    if (!strcmp(m, "mov")) {
        if (n != 2) return 0;
        if (s->genre == O_IMM && d->genre == O_REG) {
            if (t == 8 && s->e.sym < 0 && (s->e.n < -0x80000000L || s->e.n > 0x7fffffffL)) { dans_code(8, 0xB8, d); valeur_n(s->e.n, 8); }
            else if (t == 8) { un(8, 0xC7, 0, 0, d, 4); immediat(s, 4); }
            else { dans_code(t, t == 1 ? 0xB0 : 0xB8, d); immediat(s, t); }
        } else if (s->genre == O_IMM) { int k = t == 8 ? 4 : t; un(t, large ? 0xC7 : 0xC6, 0, 0, d, k); immediat(s, k); }
        else if (s->genre == O_REG) un(t, 0x88 + large, s->reg, t == 1, d, 0);
        else if (d->genre == O_REG) un(t, 0x8A + large, d->reg, t == 1, s, 0);
        else return 0;
        return 1;
    }
    if (!strcmp(m, "test")) {
        if (n != 2) return 0;
        if (s->genre == O_IMM) { int k = t == 8 ? 4 : t; un(t, 0xF6 + large, 0, 0, d, k); immediat(s, k); }
        else if (s->genre == O_REG) un(t, 0x84 + large, s->reg, t == 1, d, 0);
        else if (d->genre == O_REG) un(t, 0x84 + large, d->reg, t == 1, s, 0);
        else return 0;
        return 1;
    }
    if (!strcmp(m, "xchg")) {
        if (n != 2) return 0;
        if (s->genre == O_REG) un(t, 0x86 + large, s->reg, t == 1, d, 0);
        else if (d->genre == O_REG) un(t, 0x86 + large, d->reg, t == 1, s, 0);
        else return 0;
        return 1;
    }
    if (!strcmp(m, "lea")) {
        if (n != 2 || s->genre != O_MEM || d->genre != O_REG || !large) return 0;
        un(t, 0x8D, d->reg, 0, s, 0);
        return 1;
    }
    if (!strcmp(m, "imul") && n > 1) {
        if (d->genre != O_REG || !large) return 0;
        if (n == 2 && s->genre != O_IMM) { deux(0, t, 0xAF, d->reg, 0, s); return 1; }
        Operande *src = n == 3 ? &op[1] : d;
        if (s->genre != O_IMM) return 0;
        if (court(s)) { un(t, 0x6B, d->reg, 0, src, 1); valeur_n(s->e.n, 1); }
        else { int k = t == 2 ? 2 : 4; un(t, 0x69, d->reg, 0, src, k); immediat(s, k); }
        return 1;
    }
    if ((i = rang(m, unaires)) >= 0) {
        if (n != 1) return 0;
        if (i < 2) un(t, 0xFE + large, i, 0, s, 0);
        else un(t, 0xF6 + large, i, 0, s, 0);
        return 1;
    }
    if (decale >= 0) {
        if (decale == 6) decale = 4;                      /* sal = shl */
        if (n == 1) { un(t, 0xD0 + large, decale, 0, d, 0); return 1; }
        if (s->genre == O_REG && s->taille == 1 && s->reg == 1) un(t, 0xD2 + large, decale, 0, d, 0);
        else if (s->genre != O_IMM) return 0;
        else if (s->e.n == 1) un(t, 0xD0 + large, decale, 0, d, 0);
        else { un(t, 0xC0 + large, decale, 0, d, 1); valeur_n(s->e.n, 1); }
        return 1;
    }
    return 0;
}
/* virgule flottante scalaire (SSE2) */
static const char *const sse[] = { "add", "mul", "sub", "div", "sqrt", "min", "max", NULL };
static const int codes_sse[] = { 0x58, 0x59, 0x5C, 0x5E, 0x51, 0x5D, 0x5F };
static int flottants(const char *m, Operande *op, int n)
{
    if (n != 2) return 0;
    Operande *s = &op[0], *d = &op[1];
    int l = strlen(m), pref, i;
    if (!strcmp(m, "movq") || !strcmp(m, "movd")) {
        int t = m[3] == 'q' ? 8 : 4;
        if (s->genre != O_XMM && d->genre != O_XMM) return 0;
        if (t == 8 && d->genre == O_XMM && s->genre != O_REG) deux(0xF3, 4, 0x7E, d->reg, 0, s);
        else if (t == 8 && s->genre == O_XMM && d->genre == O_MEM) deux(0x66, 4, 0xD6, s->reg, 0, d);
        else if (d->genre == O_XMM) deux(0x66, t, 0x6E, d->reg, 0, s);
        else deux(0x66, t, 0x7E, s->reg, 0, d);
        return 1;
    }
    /* transferts de 128 bits */
    if (!strcmp(m, "movups") || !strcmp(m, "movaps") || !strcmp(m, "movupd") || !strcmp(m, "movapd") || !strcmp(m, "movdqu") || !strcmp(m, "movdqa")) {
        int dq = m[3] == 'd' && m[4] == 'q';
        pref = dq ? (m[5] == 'u' ? 0xF3 : 0x66) : m[l - 1] == 'd' ? 0x66 : 0;
        int code = dq ? 0x6F : m[3] == 'u' ? 0x10 : 0x28;
        if (d->genre == O_XMM) deux(pref, 4, code, d->reg, 0, s);
        else if (s->genre == O_XMM && d->genre == O_MEM) deux(pref, 4, code + (dq ? 0x10 : 1), s->reg, 0, d);
        else return 0;
        return 1;
    }
    if (!strcmp(m, "ucomisd") || !strcmp(m, "comisd") || !strcmp(m, "ucomiss") || !strcmp(m, "comiss")) {
        if (d->genre != O_XMM) return 0;
        deux(m[l - 1] == 'd' ? 0x66 : 0, 4, m[0] == 'u' ? 0x2E : 0x2F, d->reg, 0, s);
        return 1;
    }
    if (!strcmp(m, "xorpd") || !strcmp(m, "andpd") || !strcmp(m, "orpd") || !strcmp(m, "pxor")) {
        if (d->genre != O_XMM) return 0;
        deux(0x66, 4, m[0] == 'x' ? 0x57 : m[0] == 'a' ? 0x54 : m[0] == 'o' ? 0x56 : 0xEF, d->reg, 0, s);
        return 1;
    }
    if (!strncmp(m, "cvtsi2s", 7)) {                       /* la source entiere donne la taille */
        int t = m[l - 1] == 'q' ? 8 : m[l - 1] == 'l' ? 4 : s->genre == O_REG ? s->taille : 0;
        if (d->genre != O_XMM || !t) return 0;
        deux(m[7] == 'd' ? 0xF2 : 0xF3, t, 0x2A, d->reg, 0, s);
        return 1;
    }
    if (!strncmp(m, "cvttsd2si", 9) || !strncmp(m, "cvttss2si", 9)) {
        if (d->genre != O_REG) return 0;
        deux(m[5] == 'd' ? 0xF2 : 0xF3, d->taille, 0x2C, d->reg, 0, s);
        return 1;
    }
    if (!strcmp(m, "cvtsd2ss") || !strcmp(m, "cvtss2sd")) {
        if (d->genre != O_XMM) return 0;
        deux(m[4] == 'd' ? 0xF2 : 0xF3, 4, 0x5A, d->reg, 0, s);
        return 1;
    }
    if (l < 4 || m[l - 2] != 's' || (m[l - 1] != 'd' && m[l - 1] != 's')) return 0;
    pref = m[l - 1] == 'd' ? 0xF2 : 0xF3;
    char base[8];
    if (l - 2 > 7) return 0;
    memcpy(base, m, l - 2);
    base[l - 2] = 0;
    if (!strcmp(base, "mov")) {
        if (d->genre == O_XMM) deux(pref, 4, 0x10, d->reg, 0, s);
        else if (s->genre == O_XMM && d->genre == O_MEM) deux(pref, 4, 0x11, s->reg, 0, d);
        else return 0;
        return 1;
    }
    if ((i = rang(base, sse)) < 0 || d->genre != O_XMM) return 0;
    deux(pref, 4, codes_sse[i], d->reg, 0, s);
    return 1;
}
int instruction(const char *m, Operande *op, int n)
{
    int i, c, l = strlen(m);
    champ_haut = 0;
    if (!n && (i = rang(m, simples)) >= 0) {
        for (const char *p = codes_simples[i]; *p; p++) octet((unsigned char)*p);
        return 1;
    }
    if (!strcmp(m, "int") && n == 1 && op[0].genre == O_IMM) { octet(0xCD); valeur_n(op[0].e.n, 1); return 1; }
    if (!strcmp(m, "ret") && n == 1 && op[0].genre == O_IMM) { octet(0xC2); valeur_n(op[0].e.n, 2); return 1; }
    /* appels et sauts */
    int appel = !strcmp(m, "call") || !strcmp(m, "callq"), saut = !strcmp(m, "jmp") || !strcmp(m, "jmpq");
    c = m[0] == 'j' && !saut ? condition(m + 1) : -1;
    if (appel || saut || c >= 0) {
        if (n != 1) return 0;
        if (op[0].etoile) {
            if (c >= 0) return 0;
            un(4, 0xFF, appel ? 2 : 4, 0, &op[0], 0);
            return 1;
        }
        if (op[0].genre != O_MEM || op[0].e.sym < 0 || op[0].base >= 0) return 0;
        if (c >= 0) octet(0x0F), octet(0x80 + c);
        else octet(appel ? 0xE8 : 0xE9);
        relocation(R_PLT32, op[0].e.sym, op[0].e.n - 4);
        valeur_n(0, 4);
        return 1;
    }
    if (!strncmp(m, "set", 3) && (c = condition(m + 3)) >= 0) {
        if (n != 1 || op[0].genre == O_IMM) return 0;
        deux(0, 1, 0x90 + c, 0, 0, &op[0]);
        return 1;
    }
    if (!strncmp(m, "cmov", 4)) {
        char t[8];
        snprintf(t, sizeof t, "%s", m + 4);
        if ((c = condition(t)) < 0 && t[0]) { int k = strlen(t) - 1; if (t[k] == 'l' || t[k] == 'q' || t[k] == 'w') t[k] = 0; c = condition(t); }
        if (c < 0 || n != 2 || op[1].genre != O_REG) return 0;
        deux(0, op[1].taille, 0x40 + c, op[1].reg, 0, &op[0]);
        return 1;
    }
    /* extensions : movzbl movsbq movslq ... */
    if ((!strncmp(m, "movz", 4) || !strncmp(m, "movs", 4)) && l == 6 && strchr("bwl", m[4]) && strchr("wlq", m[5])) {
        if (n != 2 || op[1].genre != O_REG) return 0;
        int t = m[5] == 'q' ? 8 : m[5] == 'l' ? 4 : 2;
        Operande s = op[0];
        if (s.genre == O_REG) s.taille = m[4] == 'b' ? 1 : m[4] == 'w' ? 2 : 4;
        if (m[4] == 'l') { if (m[3] != 's') return 0; un(8, 0x63, op[1].reg, 0, &s, 0); return 1; }
        deux(0, t, (m[3] == 'z' ? 0xB6 : 0xBE) + (m[4] == 'w'), op[1].reg, 0, &s);
        return 1;
    }
    /* bits : bt bts btr btc, bsf bsr, bswap */
    static const char *const bits[] = { "bt", "bts", "btr", "btc", "bsf", "bsr", NULL };
    char mb[8];
    snprintf(mb, sizeof mb, "%s", m);
    if (rang(mb, bits) < 0 && l > 1 && l < 8 && strchr("wlq", m[l - 1])) mb[l - 1] = 0;
    if (strlen(m) < 8 && (i = rang(mb, bits)) >= 0 && n == 2) {
        int t = mb[strlen(m) - 1] ? 0 : op[1].genre == O_REG ? op[1].taille : op[0].genre == O_REG ? op[0].taille : 0;
        if (strcmp(mb, m)) t = m[l - 1] == 'w' ? 2 : m[l - 1] == 'l' ? 4 : 8;
        else if (op[1].genre == O_REG) t = op[1].taille;
        if (!t) return 0;
        if (i >= 4) { if (op[1].genre != O_REG) return 0; deux(0, t, i == 4 ? 0xBC : 0xBD, op[1].reg, 0, &op[0]); }
        else if (op[0].genre == O_IMM) {
            unsigned char code[2] = { 0x0F, 0xBA };
            modrm(0, t, code, 2, 4 + i, 0, &op[1], 1);
            valeur_n(op[0].e.n, 1);
        } else if (op[0].genre == O_REG) deux(0, t, 0xA3 + 8 * i, op[0].reg, 0, &op[1]);
        else return 0;
        return 1;
    }
    if (!strncmp(m, "bswap", 5) && n == 1 && op[0].genre == O_REG && op[0].taille >= 4) {
        int rex = (op[0].taille == 8 ? 8 : 0) | (op[0].reg >= 8);
        if (rex) octet(0x40 | rex);
        octet(0x0F); octet(0xC8 + (op[0].reg & 7));
        return 1;
    }
    /* xadd et cmpxchg : registre, puis registre ou memoire */
    int xadd = !strncmp(m, "xadd", 4) && l <= 5, cmpx = !strncmp(m, "cmpxchg", 7) && l <= 8;
    if ((xadd || cmpx) && n == 2 && op[0].genre == O_REG && op[1].genre != O_IMM) {
        deux(0, op[0].taille, (xadd ? 0xC0 : 0xB0) + (op[0].taille != 1), op[0].reg, op[0].taille == 1, &op[1]);
        return 1;
    }
    for (i = 0; i < n; i++) if (op[i].genre == O_XMM) return flottants(m, op, n);
    if (!strcmp(m, "movabs") || !strcmp(m, "movabsq")) {
        if (n != 2 || op[0].genre != O_IMM || op[1].genre != O_REG) return 0;
        dans_code(8, 0xB8, &op[1]);
        immediat(&op[0], 8);
        return 1;
    }
    if (connu(m) && entiers(m, 0, op, n)) return 1;
    if (l > 1 && strchr("bwlq", m[l - 1])) {
        char base[16];
        if (l - 1 < 16) {
            memcpy(base, m, l - 1);
            base[l - 1] = 0;
            int t = m[l - 1] == 'b' ? 1 : m[l - 1] == 'w' ? 2 : m[l - 1] == 'l' ? 4 : 8;
            if (connu(base)) return entiers(base, t, op, n);
        }
    }
    return flottants(m, op, n);
}
