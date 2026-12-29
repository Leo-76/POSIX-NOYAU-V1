/* c17 : objet produit, code x86_64, initialiseurs, instructions et fonctions */

/* ---------- objet en construction ---------- */
enum { SEC_AUCUNE, SEC_CODE, SEC_RO, SEC_DON, SEC_BSS, SEC_TDATA, SEC_TBSS, NSEC };
typedef struct { unsigned char *p; size_t n, cap; } Tampon;
typedef struct { char *nom; int sec, global; long valeur, taille; } Symbole;
typedef struct { long ou; int type, sym; long ajout; } Reloc;
enum { R_64 = 1, R_PC32 = 2, R_PLT32 = 4, R_32 = 10, R_32S = 11, R_TPOFF32 = 23 };
static Tampon sec[NSEC];
static long taille_bss, taille_tbss;
static Symbole *syms;
static int nsyms, capsyms;
static Reloc *relocs[NSEC];
static int nrelocs[NSEC], caprelocs[NSEC];

static void octets(Tampon *t, const void *p, size_t n)
{
    if (t->n + n > t->cap) {
        while (t->n + n > t->cap) t->cap = t->cap * 2 + 4096;
        if (!(t->p = realloc(t->p, t->cap))) { fputs("c17: memoire insuffisante\n", stderr); exit(1); }
    }
    if (p) memcpy(t->p + t->n, p, n); else memset(t->p + t->n, 0, n);
    t->n += n;
}
static void aligne(Tampon *t, int a) { while (t->n % a) octets(t, NULL, 1); }
static int symbole(const char *nom, int s, long valeur, long taille, int global)
{
    if (nsyms == capsyms) syms = realloc(syms, (capsyms = capsyms * 2 + 64) * sizeof *syms);
    syms[nsyms] = (Symbole){ copie(nom, strlen(nom)), s, global, valeur, taille };
    return nsyms++;
}
static void relocation(int s, long ou, int type, int sym, long ajout)
{
    if (nrelocs[s] == caprelocs[s]) relocs[s] = realloc(relocs[s], (caprelocs[s] = caprelocs[s] * 2 + 64) * sizeof(Reloc));
    relocs[s][nrelocs[s]++] = (Reloc){ ou, type, sym, ajout };
}
static int symbole_de(Var *v)          /* cree au besoin une reference externe */
{
    if (v->sym < 0) v->sym = symbole(v->nom, SEC_AUCUNE, 0, 0, 1);
    return v->sym;
}
static int compteur;
static Var *chaine_anonyme(const char *o, int n)
{
    char nom[32];
    snprintf(nom, sizeof nom, ".Lc%d", compteur++);
    Var *v = zalloc(sizeof *v);
    v->nom = copie(nom, strlen(nom)); v->type = tableau(&t_char, n);
    v->sym = symbole(nom, SEC_RO, sec[SEC_RO].n, n, 0);
    octets(&sec[SEC_RO], o, n);
    return v;
}

static int cadre;                  /* octets de variables locales */
static void genere(Noeud *n);

/* ---------- instructions machine ---------- */
static void o1(int a) { unsigned char c = a; octets(&sec[SEC_CODE], &c, 1); }
static void o2(int a, int b) { o1(a); o1(b); }
static void o3(int a, int b, int c) { o1(a); o1(b); o1(c); }
static void o4(int a, int b, int c, int d) { o2(a, b); o2(c, d); }
static void d32(long v) { int x = (int)v; octets(&sec[SEC_CODE], &x, 4); }
static int profondeur;
static void pousse(void) { o1(0x50); profondeur++; }
static void tire_rdi(void) { o1(0x5F); profondeur--; }
static void tire_rax(void) { o1(0x58); profondeur--; }

static long *lbl_pos;
static int nlbl, caplbl;
static struct { long ou; int lbl; } *sauts;
static int nsauts, capsauts;
static int etiquette_neuve(void)
{
    if (nlbl == caplbl) lbl_pos = realloc(lbl_pos, (caplbl = caplbl * 2 + 64) * sizeof *lbl_pos);
    lbl_pos[nlbl] = -1;
    return nlbl++;
}
static void ici(int l) { lbl_pos[l] = sec[SEC_CODE].n; }
static void saut(int code, int l)          /* code : 0xE9 jmp, sinon 0F xx */
{
    if (code == 0xE9) o1(0xE9); else o2(0x0F, code);
    if (nsauts == capsauts) sauts = realloc(sauts, (capsauts = capsauts * 2 + 64) * sizeof *sauts);
    sauts[nsauts].ou = sec[SEC_CODE].n; sauts[nsauts++].lbl = l;
    d32(0);
}
static void resout_sauts(void)
{
    for (int i = 0; i < nsauts; i++) {
        int x = (int)(lbl_pos[sauts[i].lbl] - (sauts[i].ou + 4));
        memcpy(sec[SEC_CODE].p + sauts[i].ou, &x, 4);
    }
    nsauts = nlbl = 0;
}
static void teste(void) { o3(0x48, 0x85, 0xC0); }          /* test rax,rax */
static void immediat(long v)
{
    if (v >= 0 && v <= 0xffffffffL) { o1(0xB8); d32(v); }
    else if (v < 0 && v >= -0x80000000L) { o3(0x48, 0xC7, 0xC0); d32(v); }
    else { o2(0x48, 0xB8); octets(&sec[SEC_CODE], &v, 8); }
}
static void normalise(Type *t)
{
    if (t->k == K_BOOL) { teste(); o3(0x0F, 0x95, 0xC0); o3(0x0F, 0xB6, 0xC0); }
    else if (!entier(t)) return;
    else if (t->taille == 1) { if (t->uns) o3(0x0F, 0xB6, 0xC0); else o4(0x48, 0x0F, 0xBE, 0xC0); }
    else if (t->taille == 2) { if (t->uns) o3(0x0F, 0xB7, 0xC0); else o4(0x48, 0x0F, 0xBF, 0xC0); }
    else if (t->taille == 4) { if (t->uns) o2(0x89, 0xC0); else o3(0x48, 0x63, 0xC0); }
}
/* ---------- nombres a virgule : la valeur reste dans rax sous forme de bits ---------- */
static int sse(Type *t) { return t->taille == 4 ? 0xF3 : 0xF2; }          /* prefixe ss ou sd */
static void vers_xmm(int x) { o4(0x66, 0x48, 0x0F, 0x6E); o1(0xC0 | x << 3); }          /* movq xmmx,rax */
static void depuis_xmm0(void) { o4(0x66, 0x48, 0x0F, 0x7E); o1(0xC0); }                  /* movq rax,xmm0 */
static void compare_xmm(Type *t, int signale, int modrm)          /* comis ou ucomis */
{
    if (t->taille == 8) o1(0x66);
    o3(0x0F, signale ? 0x2F : 0x2E, modrm);
}
static void entier_vers_reel(Type *t)            /* rax (avec signe) -> xmm0 */
{
    o1(sse(t)); o4(0x48, 0x0F, 0x2A, 0xC0);
}
/* la valeur de rax, de type "de", prend le type "vers" */
static long reserve_cadre(long n) { cadre = (cadre + (n + 15) / 16 * 16 + 15) & ~15; return -cadre; }
/* ---------- long double : la valeur est l'adresse d'un objet de 16 octets, calcule par le x87 ---------- */
static void lea_local(int reg, int decal);
static void x87_local(int code, int modrm, long d) { o2(code, 0x85 | modrm << 3); d32(d); }          /* [rbp+d] */
static void x87_rax(int code, int modrm) { o2(code, modrm << 3); }                                    /* [rax] */
static void range_local(long d) { o3(0x48, 0x89, 0x85); d32(d); }          /* mov [rbp+d],rax */
static void charge_local(long d) { o3(0x48, 0x8B, 0x85); d32(d); }          /* mov rax,[rbp+d] */
static void depile_etendu(void)          /* st0 dans un temporaire ; rax = son adresse */
{
    long t = reserve_cadre(16);
    x87_local(0xDB, 7, t);
    lea_local(0, t);
}
/* st0 -> entier signe de 64 bits dans rax, en tronquant */
static void tronque_x87(void)
{
    long t = reserve_cadre(16);
    x87_local(0xD9, 7, t);                                             /* fnstcw */
    o3(0x0F, 0xB7, 0x8D); d32(t);                                      /* movzx ecx, mot de controle */
    o2(0x81, 0xC9); d32(0x0C00);                                       /* or ecx : arrondi vers zero */
    o3(0x66, 0x89, 0x8D); d32(t + 2);
    x87_local(0xD9, 5, t + 2);                                         /* fldcw */
    x87_local(0xDF, 7, t + 8);                                         /* fistp qword */
    x87_local(0xD9, 5, t);
    charge_local(t + 8);
}
static void convertit_etendu(Type *de, Type *vers)
{
    if (etendu(de) && etendu(vers)) return;
    if (etendu(vers)) {
        long t = reserve_cadre(16);
        range_local(t);
        if (reel(de)) x87_local(de->taille == 4 ? 0xD9 : 0xDD, 0, t);          /* fld dword ou qword */
        else {
            x87_local(0xDF, 5, t);                                              /* fild qword */
            if (de->uns && de->taille == 8) {          /* au-dela de 2^63 : ajouter 2^64 */
                int fin = etiquette_neuve();
                teste(); saut(0x89, fin);
                immediat(0x43F0000000000000L); range_local(t);
                x87_local(0xDC, 0, t);                                          /* fadd qword */
                ici(fin);
            }
        }
        depile_etendu();
        return;
    }
    x87_rax(0xDB, 5);                                                           /* fld tbyte [rax] */
    if (reel(vers)) {
        long t = reserve_cadre(8);
        x87_local(vers->taille == 4 ? 0xD9 : 0xDD, 3, t);                       /* fstp */
        if (vers->taille == 4) { o2(0x8B, 0x85); d32(t); } else charge_local(t);
        return;
    }
    if (vers->k == K_BOOL) {
        o2(0xD9, 0xEE); o2(0xDF, 0xE9); o2(0xDD, 0xD8);                         /* fldz ; fucomip ; fstp st0 */
        o3(0x0F, 0x95, 0xC0); o3(0x0F, 0x9A, 0xC1); o2(0x08, 0xC8); o3(0x0F, 0xB6, 0xC0);
        return;
    }
    if (vers->uns && vers->taille == 8) {
        int petit = etiquette_neuve(), fin = etiquette_neuve();
        long t = reserve_cadre(8);
        immediat(0x43E0000000000000L); range_local(t);                          /* 2^63 */
        x87_local(0xDD, 0, t);                                                  /* st0 = 2^63, st1 = x */
        o2(0xD9, 0xC9); o2(0xDB, 0xE9);                                         /* fxch ; fucomi st0,st1 */
        saut(0x82, petit);
        o2(0xD8, 0xE1);                                                         /* fsub st0,st1 */
        o2(0xDD, 0xD9);                                                         /* fstp st1 */
        tronque_x87(); o4(0x48, 0x0F, 0xBA, 0xF8); o1(63); saut(0xE9, fin);
        ici(petit); o2(0xDD, 0xD9); tronque_x87();
        ici(fin);
        return;
    }
    tronque_x87();
    normalise(vers);
}
static void convertit(Type *de, Type *vers)
{
    if (vers->k == K_VOID) return;
    if (etendu(de) || etendu(vers)) { convertit_etendu(de, vers); return; }
    if (!reel(de) && !reel(vers)) { normalise(vers); return; }
    if (reel(de) && reel(vers)) {
        if (de->taille == vers->taille) return;
        vers_xmm(0); o4(sse(de), 0x0F, 0x5A, 0xC0); depuis_xmm0();          /* cvtss2sd, cvtsd2ss */
        return;
    }
    if (reel(vers)) {
        if (de->uns && de->taille == 8) {          /* au-dela de 2^63 : moitie, puis double */
            int grand = etiquette_neuve(), fin = etiquette_neuve();
            teste(); saut(0x88, grand);
            entier_vers_reel(vers); saut(0xE9, fin);
            ici(grand);
            o3(0x48, 0x89, 0xC7); o3(0x48, 0xD1, 0xEF); o3(0x83, 0xE0, 0x01); o3(0x48, 0x09, 0xC7);
            o1(sse(vers)); o4(0x48, 0x0F, 0x2A, 0xC7);
            o4(sse(vers), 0x0F, 0x58, 0xC0);
            ici(fin);
        } else entier_vers_reel(vers);
        depuis_xmm0();
        return;
    }
    vers_xmm(0);
    if (vers->k == K_BOOL) {                       /* vrai si different de zero, NaN compris */
        o3(0x0F, 0x57, 0xC9); compare_xmm(de, 0, 0xC1);
        o3(0x0F, 0x95, 0xC0); o3(0x0F, 0x9A, 0xC1); o2(0x08, 0xC8); o3(0x0F, 0xB6, 0xC0);
        return;
    }
    if (vers->uns && vers->taille == 8) {
        int petit = etiquette_neuve(), fin = etiquette_neuve();
        o2(0x48, 0xB8);
        long limite = bits_reels(de, 9223372036854775808.0);
        octets(&sec[SEC_CODE], &limite, 8);
        vers_xmm(1); compare_xmm(de, 0, 0xC1); saut(0x82, petit);
        o4(sse(de), 0x0F, 0x5C, 0xC1);
        o1(sse(de)); o4(0x48, 0x0F, 0x2C, 0xC0); o4(0x48, 0x0F, 0xBA, 0xF8); o1(63); saut(0xE9, fin);
        ici(petit); o1(sse(de)); o4(0x48, 0x0F, 0x2C, 0xC0);
        ici(fin);
        return;
    }
    o1(sse(de)); o4(0x48, 0x0F, 0x2C, 0xC0);       /* cvtt : arrondi vers zero */
    normalise(vers);
}
static void operation_reelle(int op, Type *t, int calme)          /* rax op rdi */
{
    if (etendu(t)) {
        if (op >= N_EQ && op <= N_LE) {
            /* st0 = a, st1 = b pour == ; pour < et <=, on compare b avec a */
            int ordre = op == N_LT || op == N_LE;
            if (ordre) { x87_rax(0xDB, 5); o2(0xDB, 0x2F); } else { o2(0xDB, 0x2F); x87_rax(0xDB, 5); }
            o2(0xDF, ordre && !calme ? 0xF1 : 0xE9); o2(0xDD, 0xD8);          /* fcomip ou fucomip ; fstp st0 */
            if (op == N_EQ) { o3(0x0F, 0x94, 0xC0); o3(0x0F, 0x9B, 0xC1); o2(0x20, 0xC8); }
            else if (op == N_NE) { o3(0x0F, 0x95, 0xC0); if (calme != 2) { o3(0x0F, 0x9A, 0xC1); o2(0x08, 0xC8); } }
            else o3(0x0F, op == N_LT ? 0x97 : 0x93, 0xC0);
            o3(0x0F, 0xB6, 0xC0);
            return;
        }
        o2(0xDB, 0x2F); x87_rax(0xDB, 5);                  /* st1 = rdi, st0 = rax */
        o2(0xDE, op == N_ADD ? 0xC1 : op == N_MUL ? 0xC9 : op == N_SUB ? 0xE1 : 0xF1);      /* rax op rdi */
        depile_etendu();
        return;
    }
    vers_xmm(0);
    o4(0x66, 0x48, 0x0F, 0x6E); o1(0xCF);                          /* movq xmm1,rdi */
    switch (op) {
    case N_ADD: case N_MUL: case N_SUB: case N_DIV:
        o4(sse(t), 0x0F, op == N_ADD ? 0x58 : op == N_MUL ? 0x59 : op == N_SUB ? 0x5C : 0x5E, 0xC1);
        depuis_xmm0();
        return;
    case N_EQ: compare_xmm(t, 0, 0xC1); o3(0x0F, 0x94, 0xC0); o3(0x0F, 0x9B, 0xC1); o2(0x20, 0xC8); break;
    case N_NE:                                     /* calme 2 : islessgreater, faux sur un NaN */
        compare_xmm(t, 0, 0xC1); o3(0x0F, 0x95, 0xC0);
        if (calme != 2) { o3(0x0F, 0x9A, 0xC1); o2(0x08, 0xC8); }
        break;
    default:                                       /* a < b, soit b > a */
        compare_xmm(t, !calme, 0xC8); o3(0x0F, op == N_LT ? 0x97 : 0x93, 0xC0);
        break;
    }
    o3(0x0F, 0xB6, 0xC0);
}
/* isnan, isinf, isfinite, isnormal, signbit, fpclassify : lecture des bits */
/* les memes classes pour un long double : fxam donne C3 C2 C0 (bits 14, 10, 8) et le signe C1 (bit 9) */
static void classement_etendu(Noeud *n)
{
    genere(n->g);
    x87_rax(0xDB, 5); o2(0xD9, 0xE5); o2(0xDF, 0xE0); o2(0xDD, 0xD8);          /* fld ; fxam ; fnstsw ax ; fstp */
    if (n->op == 4) { o3(0xC1, 0xE8, 9); o3(0x83, 0xE0, 1); return; }
    o1(0x25); d32(0x4500);                                              /* and eax */
    if (n->op == 5) {
        long *v = (long *)n->nom;
        static const int codes[] = { 0x0100, 0x0500, 0x0400, 0x4400, 0x4000 };          /* nan, inf, normal, sous-normal, zero */
        int fin = etiquette_neuve();
        o2(0x89, 0xC1);
        for (int i = 0; i < 5; i++) {
            int autre = etiquette_neuve();
            o2(0x81, 0xF9); d32(codes[i]); saut(0x85, autre);
            immediat(v[i]); saut(0xE9, fin);
            ici(autre);
        }
        immediat(v[0]);
        ici(fin);
        return;
    }
    if (n->op == 2) {          /* fini : ni nan ni infini, soit C0 nul */
        o1(0xA9); d32(0x0100); o3(0x0F, 0x94, 0xC0);
    } else {
        o1(0x3D); d32(n->op == 0 ? 0x0100 : n->op == 1 ? 0x0500 : 0x0400); o3(0x0F, 0x94, 0xC0);
    }
    o3(0x0F, 0xB6, 0xC0);
}
static void classement(Noeud *n)
{
    Type *t = n->g->type;
    if (etendu(t)) { classement_etendu(n); return; }
    int court = t->taille == 4;
    long infini = court ? 0xFF000000L : (long)0xFFE0000000000000UL, mini = court ? 0x01000000L : 0x0020000000000000L;
    genere(n->g);
    if (n->op == 4) {
        if (court) o3(0xC1, 0xE8, 31); else o4(0x48, 0xC1, 0xE8, 63);
        return;
    }
    if (court) o2(0x01, 0xC0); else o3(0x48, 0x01, 0xC0);          /* le signe disparait */
    if (n->op == 5) {
        long *v = (long *)n->nom;
        int zero = etiquette_neuve(), sous = etiquette_neuve(), normal = etiquette_neuve(), inf = etiquette_neuve(), fin = etiquette_neuve();
        teste(); saut(0x84, zero);
        o2(0x48, 0xBF); octets(&sec[SEC_CODE], &mini, 8); o3(0x48, 0x39, 0xF8); saut(0x82, sous);
        o2(0x48, 0xBF); octets(&sec[SEC_CODE], &infini, 8); o3(0x48, 0x39, 0xF8); saut(0x82, normal); saut(0x84, inf);
        immediat(v[0]); saut(0xE9, fin);
        ici(inf); immediat(v[1]); saut(0xE9, fin);
        ici(normal); immediat(v[2]); saut(0xE9, fin);
        ici(sous); immediat(v[3]); saut(0xE9, fin);
        ici(zero); immediat(v[4]);
        ici(fin);
        return;
    }
    if (n->op == 3) {                              /* mini <= a < infini */
        long etendue = infini - mini;
        o2(0x48, 0xBF); octets(&sec[SEC_CODE], &mini, 8); o3(0x48, 0x29, 0xF8);
        infini = etendue;
    }
    o2(0x48, 0xBF); octets(&sec[SEC_CODE], &infini, 8); o3(0x48, 0x39, 0xF8);
    o3(0x0F, n->op == 0 ? 0x97 : n->op == 1 ? 0x94 : 0x92, 0xC0);
    o3(0x0F, 0xB6, 0xC0);
}
static void charge(Type *t)             /* rax : adresse -> valeur */
{
    if (agregat(t) || t->k == K_FONCTION) return;
    if (etendu(t)) {          /* une copie : la valeur ne suit pas les affectations suivantes */
        long c = reserve_cadre(16);
        o3(0x48, 0x8B, 0x08); o3(0x48, 0x89, 0x8D); d32(c);
        o4(0x48, 0x8B, 0x48, 0x08); o3(0x48, 0x89, 0x8D); d32(c + 8);
        lea_local(0, c);
        return;
    }
    if (t->taille == 1) { if (t->uns) o3(0x0F, 0xB6, 0x00); else o4(0x48, 0x0F, 0xBE, 0x00); }
    else if (t->taille == 2) { if (t->uns) o3(0x0F, 0xB7, 0x00); else o4(0x48, 0x0F, 0xBF, 0x00); }
    else if (t->taille == 4) { if (t->uns) o2(0x8B, 0x00); else o3(0x48, 0x63, 0x00); }
    else o3(0x48, 0x8B, 0x00);
}
static void copie_bloc(long n)          /* rsi = rax, rdi deja place ; rend rax = destination */
{
    o3(0x48, 0x89, 0xC6); o1(0xB9); d32(n); o2(0xF3, 0xA4);
    o3(0x48, 0x89, 0xF8); o2(0x48, 0x2D); d32(n);
}
static void range(Type *t)              /* valeur dans rax, adresse au sommet de la pile */
{
    tire_rdi();
    if (t->k == K_STRUCT) { copie_bloc(t->taille); return; }
    if (etendu(t)) {          /* rax garde la source */
        o3(0x48, 0x8B, 0x08); o3(0x48, 0x89, 0x0F);
        o4(0x48, 0x8B, 0x48, 0x08); o4(0x48, 0x89, 0x4F, 0x08);
        return;
    }
    if (t->taille == 1) o2(0x88, 0x07);
    else if (t->taille == 2) o3(0x66, 0x89, 0x07);
    else if (t->taille == 4) o2(0x89, 0x07);
    else o3(0x48, 0x89, 0x07);
}
/* ---------- champs de bits : l'adresse est celle de l'unite qui les contient ---------- */
static void decale(int reg, int sens, int n)          /* C1 /4 shl, /5 shr, /7 sar */
{
    o3(0x48, 0xC1, 0xC0 | sens << 3 | reg); o1(n);
}
static void etend_champ(Membre *m)                    /* garde les bits bas de rax */
{
    decale(0, 4, 64 - m->largeur);
    decale(0, champ_non_signe(m) ? 5 : 7, 64 - m->largeur);
}
static void charge_champ(Membre *m)                   /* rax : adresse -> valeur */
{
    int t = m->type->taille;
    if (t == 1) o3(0x0F, 0xB6, 0x00); else if (t == 2) o3(0x0F, 0xB7, 0x00); else if (t == 4) o2(0x8B, 0x00); else o3(0x48, 0x8B, 0x00);
    decale(0, 4, 64 - m->bit - m->largeur);
    decale(0, champ_non_signe(m) ? 5 : 7, 64 - m->largeur);
}
static void range_champ(Membre *m)                    /* valeur dans rax, adresse au sommet de la pile */
{
    int t = m->type->taille;
    long masque = m->largeur == 64 ? -1L : (long)((1UL << m->largeur) - 1);
    tire_rdi();
    o3(0x48, 0x89, 0xC2);                                          /* rdx = valeur */
    o2(0x48, 0xB9); octets(&sec[SEC_CODE], &masque, 8);             /* rcx = masque */
    o3(0x48, 0x21, 0xCA);
    if (t == 1) o3(0x0F, 0xB6, 0x37); else if (t == 2) o3(0x0F, 0xB7, 0x37); else if (t == 4) o2(0x8B, 0x37); else o3(0x48, 0x8B, 0x37);
    decale(2, 4, m->bit); decale(1, 4, m->bit);
    o3(0x48, 0xF7, 0xD1); o3(0x48, 0x21, 0xCE); o3(0x48, 0x09, 0xD6);
    if (t == 1) o3(0x40, 0x88, 0x37); else if (t == 2) o3(0x66, 0x89, 0x37); else if (t == 4) o2(0x89, 0x37); else o3(0x48, 0x89, 0x37);
    etend_champ(m);
}
static void lea_local(int reg, int decal) { o3(0x48, 0x8D, 0x85 | reg << 3); d32(decal); }
static void adresse(Noeud *n)
{
    switch (n->genre) {
    case N_VAR:
        if (n->var->vla) { o3(0x48, 0x8B, 0x85); d32(n->var->offset); }
        else if (n->var->local) lea_local(0, n->var->offset);
        else if (n->var->tls) {          /* mov rax,%fs:0 ; lea rax,[rax+deplacement] */
            o4(0x64, 0x48, 0x8B, 0x04); o1(0x25); d32(0);
            o3(0x48, 0x8D, 0x80); relocation(SEC_CODE, sec[SEC_CODE].n, R_TPOFF32, symbole_de(n->var), 0); d32(0);
        }
        else { o3(0x48, 0x8D, 0x05); relocation(SEC_CODE, sec[SEC_CODE].n, R_PC32, symbole_de(n->var), -4); d32(0); }
        return;
    case N_DEREF: genere(n->g); return;
    case N_LITTERAL: genere(n->g); lea_local(0, n->var->offset); return;
    case N_MEMBRE: adresse(n->g); if (n->val) { o2(0x48, 0x05); d32(n->val); } return;
    default:
        if (n->type->k == K_STRUCT) { genere(n); return; }          /* sa valeur est une adresse */
        ERR_MOT(n->mot, "expression sans adresse");
    }
}
static void operation(int op, Type *t, int non_signe)          /* rax op rdi */
{
    switch (op) {
    case N_ADD: o3(0x48, 0x01, 0xF8); break;
    case N_SUB: o3(0x48, 0x29, 0xF8); break;
    case N_MUL: o4(0x48, 0x0F, 0xAF, 0xC7); break;
    case N_ET: o3(0x48, 0x21, 0xF8); break;
    case N_OU: o3(0x48, 0x09, 0xF8); break;
    case N_XOR: o3(0x48, 0x31, 0xF8); break;
    case N_DIV: case N_MOD:
        if (t->uns) { o2(0x31, 0xD2); o3(0x48, 0xF7, 0xF7); }
        else { o2(0x48, 0x99); o3(0x48, 0xF7, 0xFF); }
        if (op == N_MOD) o3(0x48, 0x89, 0xD0);
        break;
    case N_DECG: o3(0x48, 0x89, 0xF9); o3(0x48, 0xD3, 0xE0); break;
    case N_DECD: o3(0x48, 0x89, 0xF9); o3(0x48, 0xD3, t->uns ? 0xE8 : 0xF8); break;
    case N_EQ: case N_NE: case N_LT: case N_LE:
        o3(0x48, 0x39, 0xF8);
        o3(0x0F, op == N_EQ ? 0x94 : op == N_NE ? 0x95 : op == N_LT ? (non_signe ? 0x92 : 0x9C) : (non_signe ? 0x96 : 0x9E), 0xC0);
        o3(0x0F, 0xB6, 0xC0);
        return;
    }
    normalise(t);
}
/* convention d'appel System V x86_64 : chaque mot de 8 octets d'un argument est ENTIER
   (registres generaux) ou SSE (registres xmm). Une structure de plus de 16 octets passe en memoire. */
enum { C_RIEN, C_SSE, C_ENTIER, C_MEMOIRE };
static void classe_de(Type *t, long decal, int *c)
{
    if (t->k == K_STRUCT) { for (Membre *m = t->membres; m; m = m->s) classe_de(m->type, decal + m->offset, c); return; }
    if (t->k == K_TABLEAU) { for (long i = 0; i < t->n; i++) classe_de(t->base, decal + i * t->base->taille, c); return; }
    int k = !reel(t) ? C_ENTIER : t->taille == 16 ? C_MEMOIRE : C_SSE;
    if (c[decal / 8] < k) c[decal / 8] = k;
}
/* nombre de mots a passer en registres, 0 si l'argument va sur la pile */
static int classes(Type *t, int *c)
{
    c[0] = c[1] = C_RIEN;
    if (etendu(t)) return 0;
    if (t->k != K_STRUCT) { c[0] = reel(t) ? C_SSE : C_ENTIER; return 1; }
    if (t->taille > 16 || t->taille == 0) return 0;
    classe_de(t, 0, c);
    if (c[0] == C_MEMOIRE || c[1] == C_MEMOIRE) return 0;
    return c[1] ? 2 : 1;
}
/* n mots en registres (0 a 5 : generaux ; 8 a 15 : xmm), ou n = 0 : sur la pile */
typedef struct { int n, r[2]; } Place;
typedef struct { int gp, fp; long pile; } Compte;
static Place place_argument(Type *t, Compte *k, long *ou)
{
    Place p = { 0, { 0, 0 } };
    int c[2], n = classes(t, c), ng = 0, nf = 0;
    for (int i = 0; i < n; i++) if (c[i] == C_SSE) nf++; else ng++;
    if (n && k->gp + ng <= 6 && k->fp + nf <= 8) {          /* tous en registres, ou aucun */
        p.n = n;
        for (int i = 0; i < n; i++) p.r[i] = c[i] == C_SSE ? 8 + k->fp++ : k->gp++;
        return p;
    }
    if (t->align >= 16) k->pile = (k->pile + 15) & ~15L;
    *ou = k->pile;
    k->pile += 8 * (par_adresse(t) ? (t->taille + 7) / 8 : 1);
    return p;
}
static void appelle(Noeud *n)
{
    Noeud *args[64];
    Place place[64];
    int na = (int)n->val, i = 0;
    long ou[64];
    Compte k = { 0, 0, 0 };
    for (Noeud *a = n->args; a; a = a->suite) args[i++] = a;
    long resultat = 0;
    int rend_struct = n->type->k == K_STRUCT, deux_x87 = rend_struct && n->type->complexe && etendu(n->type->complexe);
    int grand = rend_struct && n->type->taille > 16 && !deux_x87;
    if (rend_struct) resultat = reserve_cadre(n->type->taille);
    if (grand) k.gp = 1;                            /* rdi : adresse du resultat */
    for (i = 0; i < na; i++) place[i] = place_argument(args[i]->type, &k, &ou[i]);
    int zone = k.pile / 8, bourre = (profondeur + zone) & 1;
    zone += bourre;
    if (zone) { o3(0x48, 0x81, 0xEC); d32(8 * zone); profondeur += zone; }
    for (i = na - 1; i >= 0; i--) {                 /* d'abord les arguments places sur la pile */
        if (place[i].n) continue;
        genere(args[i]);
        if (par_adresse(args[i]->type)) {
            o4(0x48, 0x8D, 0xBC, 0x24); d32(ou[i]);                     /* lea rdi,[rsp+ou] */
            o3(0x48, 0x89, 0xC6); o1(0xB9); d32(args[i]->type->taille); o2(0xF3, 0xA4);
        } else { o4(0x48, 0x89, 0x84, 0x24); d32(ou[i]); }
    }
    for (i = na - 1; i >= 0; i--) {
        if (!place[i].n) continue;
        genere(args[i]);
        if (args[i]->type->k != K_STRUCT) { pousse(); continue; }
        long copie_ = reserve_cadre(16);            /* copie : ne pas lire au-dela de la structure */
        lea_local(7, copie_); copie_bloc(args[i]->type->taille);
        if (place[i].n > 1) { o2(0xFF, 0x70); o1(8); profondeur++; }
        o2(0xFF, 0x30); profondeur++;
    }
    if (grand) { lea_local(0, resultat); pousse(); }
    Noeud *f = n->g;
    int direct = f->genre == N_ADRESSE && f->g->genre == N_VAR && f->g->type->k == K_FONCTION;
    if (!direct) { genere(f); o3(0x49, 0x89, 0xC3); }          /* mov r11,rax */
    static const unsigned char tire[6][2] = { { 0x5F, 0 }, { 0x5E, 0 }, { 0x5A, 0 }, { 0x59, 0 }, { 0x41, 0x58 }, { 0x41, 0x59 } };
    if (grand) tire_rdi();
    for (i = 0; i < na; i++) for (int j = 0; j < place[i].n; j++) {
        int r = place[i].r[j];
        if (r >= 8) { tire_rax(); vers_xmm(r - 8); }
        else { o1(tire[r][0]); if (tire[r][1]) o1(tire[r][1]); profondeur--; }
    }
    /* setjmp revient deux fois : les valeurs en attente sur la pile sont gardees dans le cadre,
       car ce qui s'execute entre les deux retours ecrit au meme endroit */
    int deux_fois = direct && strstr(f->g->var->nom, "setjmp") ? profondeur : 0;
    long abri = deux_fois ? reserve_cadre(8 * deux_fois) : 0;
    for (i = 0; i < deux_fois; i++) { o4(0x48, 0x8B, 0x84, 0x24); d32(8 * i); o3(0x48, 0x89, 0x85); d32(abri + 8 * i); }
    if (k.fp) immediat(k.fp); else o2(0x31, 0xC0);             /* al : nombre de registres xmm */
    if (direct) { o1(0xE8); relocation(SEC_CODE, sec[SEC_CODE].n, R_PLT32, symbole_de(f->g->var), -4); d32(0); }
    else o3(0x41, 0xFF, 0xD3);
    for (i = 0; i < deux_fois; i++) { o3(0x4C, 0x8B, 0x9D); d32(abri + 8 * i); o4(0x4C, 0x89, 0x9C, 0x24); d32(8 * i); }
    if (zone) { o3(0x48, 0x81, 0xC4); d32(8 * zone); profondeur -= zone; }
    if (rend_struct) {
        if (deux_x87) {          /* partie reelle dans st0, imaginaire dans st1 */
            x87_local(0xDB, 7, resultat); x87_local(0xDB, 7, resultat + 16);
            lea_local(0, resultat);
        } else if (!grand) {          /* mots ENTIER dans rax puis rdx, mots SSE dans xmm0 puis xmm1 */
            int c[2], nm = classes(n->type, c), ng = 0, nf = 0;
            if (!nm && n->type->taille) {          /* une structure d'un long double revient dans st0 */
                if (!que_des_etendus(n->type)) ERR_MOT(n->mot, "union avec long double par valeur : non compilee par c17");
                x87_local(0xDB, 7, resultat);
            }
            for (i = 0; i < nm; i++) {
                if (c[i] == C_SSE) { o3(0x66, 0x0F, 0xD6); o1(0x85 | nf++ << 3); }
                else o3(0x48, 0x89, ng++ ? 0x95 : 0x85);
                d32(resultat + 8 * i);
            }
            lea_local(0, resultat);
        }
    } else if (etendu(n->type)) depile_etendu();
    else if (reel(n->type)) depuis_xmm0();
    else normalise(n->type);
}
