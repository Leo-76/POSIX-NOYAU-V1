/* c17 : objet produit, code x86_64, initialiseurs, instructions et fonctions */

/* ---------- objet en construction ---------- */
enum { SEC_AUCUNE, SEC_CODE, SEC_RO, SEC_DON, SEC_BSS, NSEC };
typedef struct { unsigned char *p; size_t n, cap; } Tampon;
typedef struct { char *nom; int sec, global; long valeur, taille; } Symbole;
typedef struct { long ou; int type, sym; long ajout; } Reloc;
enum { R_64 = 1, R_PC32 = 2, R_PLT32 = 4, R_32 = 10, R_32S = 11 };
static Tampon sec[NSEC];
static long taille_bss;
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
static void charge(Type *t)             /* rax : adresse -> valeur */
{
    if (agregat(t) || t->k == K_FONCTION) return;
    if (t->k == K_FLOTTANT) ERR_MOT(mot, "les nombres a virgule ne sont pas compiles par c17");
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
    if (t->taille == 1) o2(0x88, 0x07);
    else if (t->taille == 2) o3(0x66, 0x89, 0x07);
    else if (t->taille == 4) o2(0x89, 0x07);
    else o3(0x48, 0x89, 0x07);
}
static void genere(Noeud *n);
static void lea_local(int reg, int decal) { o3(0x48, 0x8D, 0x85 | reg << 3); d32(decal); }
static void adresse(Noeud *n)
{
    switch (n->genre) {
    case N_VAR:
        if (n->var->local) lea_local(0, n->var->offset);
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
/* convention d'appel : une structure de 16 octets au plus occupe un ou deux registres
   (tous ou aucun), les autres sont copiees sur la pile ; rend le premier registre ou -1 */
static int place_argument(Type *t, int *reg, long *pile, long *ou)
{
    int mots = t->k == K_STRUCT ? (t->taille + 7) / 8 : 1;
    if ((t->k != K_STRUCT || t->taille <= 16) && *reg + mots <= 6) { int r = *reg; *reg += mots; return r; }
    *ou = *pile;
    *pile += 8 * mots;
    return -1;
}
static long reserve_cadre(long n) { cadre = (cadre + (n + 15) / 16 * 16 + 15) & ~15; return -cadre; }
static void appelle(Noeud *n)
{
    Noeud *args[64];
    int na = (int)n->val, i = 0, reg = 0, premier[64];
    long ou[64], pile = 0;
    for (Noeud *a = n->args; a; a = a->suite) args[i++] = a;
    long resultat = 0;
    int rend_struct = n->type->k == K_STRUCT, grand = rend_struct && n->type->taille > 16;
    if (rend_struct) resultat = reserve_cadre(n->type->taille);
    if (grand) reg = 1;                             /* rdi : adresse du resultat */
    for (i = 0; i < na; i++) premier[i] = place_argument(args[i]->type, &reg, &pile, &ou[i]);
    int zone = pile / 8, bourre = (profondeur + zone) & 1;
    zone += bourre;
    if (zone) { o3(0x48, 0x81, 0xEC); d32(8 * zone); profondeur += zone; }
    for (i = na - 1; i >= 0; i--) {                 /* d'abord les arguments places sur la pile */
        if (premier[i] >= 0) continue;
        genere(args[i]);
        if (args[i]->type->k == K_STRUCT) {
            o4(0x48, 0x8D, 0xBC, 0x24); d32(ou[i]);                     /* lea rdi,[rsp+ou] */
            o3(0x48, 0x89, 0xC6); o1(0xB9); d32(args[i]->type->taille); o2(0xF3, 0xA4);
        } else { o4(0x48, 0x89, 0x84, 0x24); d32(ou[i]); }
    }
    for (i = na - 1; i >= 0; i--) {
        if (premier[i] < 0) continue;
        genere(args[i]);
        if (args[i]->type->k != K_STRUCT) { pousse(); continue; }
        long copie_ = reserve_cadre(16);            /* copie : ne pas lire au-dela de la structure */
        lea_local(7, copie_); copie_bloc(args[i]->type->taille);
        if (args[i]->type->taille > 8) { o2(0xFF, 0x70); o1(8); profondeur++; }
        o2(0xFF, 0x30); profondeur++;
    }
    if (grand) { lea_local(0, resultat); pousse(); }
    Noeud *f = n->g;
    int direct = f->genre == N_ADRESSE && f->g->genre == N_VAR && f->g->type->k == K_FONCTION;
    if (!direct) { genere(f); o3(0x49, 0x89, 0xC3); }          /* mov r11,rax */
    static const unsigned char tire[6][2] = { { 0x5F, 0 }, { 0x5E, 0 }, { 0x5A, 0 }, { 0x59, 0 }, { 0x41, 0x58 }, { 0x41, 0x59 } };
    for (i = 0; i < reg; i++) { o1(tire[i][0]); if (tire[i][1]) o1(tire[i][1]); profondeur--; }
    /* setjmp revient deux fois : les valeurs en attente sur la pile sont gardees dans le cadre,
       car ce qui s'execute entre les deux retours ecrit au meme endroit */
    int deux_fois = direct && strstr(f->g->var->nom, "setjmp") ? profondeur : 0;
    long abri = deux_fois ? reserve_cadre(8 * deux_fois) : 0;
    for (i = 0; i < deux_fois; i++) { o4(0x48, 0x8B, 0x84, 0x24); d32(8 * i); o3(0x48, 0x89, 0x85); d32(abri + 8 * i); }
    o2(0x31, 0xC0);                                            /* al = 0 : aucun registre vectoriel */
    if (direct) { o1(0xE8); relocation(SEC_CODE, sec[SEC_CODE].n, R_PLT32, symbole_de(f->g->var), -4); d32(0); }
    else o3(0x41, 0xFF, 0xD3);
    for (i = 0; i < deux_fois; i++) { o3(0x4C, 0x8B, 0x9D); d32(abri + 8 * i); o4(0x4C, 0x89, 0x9C, 0x24); d32(8 * i); }
    if (zone) { o3(0x48, 0x81, 0xC4); d32(8 * zone); profondeur -= zone; }
    if (rend_struct) {
        if (!grand) {
            o3(0x48, 0x89, 0x85); d32(resultat);            /* mov [rbp+r],rax */
            o3(0x48, 0x89, 0x95); d32(resultat + 8);        /* mov [rbp+r+8],rdx */
            lea_local(0, resultat);
        }
    } else normalise(n->type);
}
