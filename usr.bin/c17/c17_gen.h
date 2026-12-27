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
static int va_gp, va_pile, va_zone;          /* pour la fonction en cours */
static void genere(Noeud *n)
{
    switch (n->genre) {
    case N_NUM: immediat(tronque(n->val, n->type)); return;
    case N_VAR: case N_MEMBRE: case N_DEREF: case N_LITTERAL: adresse(n); charge(n->type); return;
    case N_ADRESSE: adresse(n->g); return;
    case N_AFFECTE: adresse(n->g); pousse(); genere(n->d); range(n->type); return;
    case N_COMPOSE: {
        Type *t = n->c->type;
        adresse(n->g); pousse();
        genere(n->d); pousse();
        o1(0x48); o4(0x8B, 0x44, 0x24, 0x08);          /* mov rax,[rsp+8] */
        charge(n->type); normalise(t);
        tire_rdi();
        operation(n->op, t, t->uns);
        normalise(n->type);
        range(n->type);
        return;
    }
    case N_POSTINC:
        adresse(n->g); pousse();
        charge(n->type); tire_rdi(); pousse();          /* rdi = adresse, ancienne valeur empilee */
        o2(0x48, 0x05); d32(n->val); normalise(n->type);
        if (n->type->taille == 1) o2(0x88, 0x07); else if (n->type->taille == 2) o3(0x66, 0x89, 0x07);
        else if (n->type->taille == 4) o2(0x89, 0x07); else o3(0x48, 0x89, 0x07);
        tire_rax();
        return;
    case N_NEG: genere(n->g); o3(0x48, 0xF7, 0xD8); normalise(n->type); return;
    case N_COMPL: genere(n->g); o3(0x48, 0xF7, 0xD0); normalise(n->type); return;
    case N_NON: genere(n->g); teste(); o3(0x0F, 0x94, 0xC0); o3(0x0F, 0xB6, 0xC0); return;
    case N_ADD: case N_SUB: case N_MUL: case N_DIV: case N_MOD: case N_ET: case N_OU: case N_XOR: case N_DECG: case N_DECD:
    case N_EQ: case N_NE: case N_LT: case N_LE:
        genere(n->d); pousse(); genere(n->g); tire_rdi();
        operation(n->genre, n->type, n->op);
        return;
    case N_ETLOG: case N_OULOG: {
        int court = etiquette_neuve(), fin = etiquette_neuve(), et = n->genre == N_ETLOG;
        genere(n->g); teste(); saut(et ? 0x84 : 0x85, court);
        genere(n->d); teste(); saut(et ? 0x84 : 0x85, court);
        immediat(et); saut(0xE9, fin);
        ici(court); immediat(!et); ici(fin);
        return;
    }
    case N_COND: {
        int sinon = etiquette_neuve(), fin = etiquette_neuve();
        genere(n->c); teste(); saut(0x84, sinon);
        genere(n->g); saut(0xE9, fin);
        ici(sinon); genere(n->d); ici(fin);
        return;
    }
    case N_VIRGULE: genere(n->g); genere(n->d); return;
    case N_CONVERSION: genere(n->g); if (n->type->k != K_VOID) normalise(n->type); return;
    case N_APPEL: appelle(n); return;
    case N_VA_DEBUT:
        if (!va_zone) ERR_MOT(n->mot, "va_start hors d'une fonction a arguments variables");
        genere(n->g);
        o2(0xC7, 0x00); d32(8 * va_gp);                          /* gp_offset */
        o3(0xC7, 0x40, 0x04); d32(176);                          /* fp_offset : aucun flottant */
        o3(0x48, 0x89, 0xC7); lea_local(0, 16 + va_pile); o4(0x48, 0x89, 0x47, 0x08);
        lea_local(0, va_zone); o4(0x48, 0x89, 0x47, 0x10);
        return;
    case N_VA_ARG: {
        int pile = etiquette_neuve(), fin = etiquette_neuve();
        genere(n->g);
        o3(0x48, 0x89, 0xC7); o2(0x8B, 0x07); o3(0x83, 0xF8, 48); saut(0x83, pile);
        o4(0x48, 0x8B, 0x47, 0x10); o2(0x8B, 0x0F); o3(0x48, 0x01, 0xC8); o3(0x83, 0x07, 8); saut(0xE9, fin);
        ici(pile); o4(0x48, 0x8B, 0x47, 0x08); o1(0x48); o4(0x83, 0x47, 0x08, 8);
        ici(fin);
        charge(n->type);
        return;
    }
    case N_VA_COPIE: genere(n->d); pousse(); genere(n->g); o3(0x48, 0x89, 0xC7); tire_rax(); copie_bloc(24); return;
    case N_INIT: {
        Var *v = n->var;
        if (agregat(v->type)) { lea_local(0, v->offset); o3(0x48, 0x89, 0xC7); o2(0x31, 0xC0); o1(0xB9); d32(v->type->taille); o2(0xF3, 0xAA); }
        for (Noeud *i = n->args; i; i = i->suite) {
            lea_local(0, v->offset + (int)i->val); pousse();
            genere(i->g); range(i->type);
        }
        return;
    }
    default: ERR_MOT(n->mot, "expression non compilee");
    }
}

/* ---------- initialiseurs ---------- */
typedef struct { Noeud tete, *fin; } Liste;
static Noeud *attente;          /* expression deja lue, a placer */
static void element(Liste *l, long decal, Type *t, Noeud *e)
{
    Noeud *i = noeud(N_INIT);
    i->val = decal; i->type = t; i->g = e; i->mot = e->mot;
    l->fin = l->fin->suite = i;
}
static long lit_init(Type *t, long decal, Liste *l);
static Membre *membre_nomme(Type *t, const char *n) { for (Membre *m = t->membres; m; m = m->s) if (m->nom && !strcmp(m->nom, n)) return m; return NULL; }
/* rend le nombre d'elements d'un tableau */
static long init_liste(Type *t, long decal, Liste *l, int accolades)
{
    long i = 0, max = 0;
    Membre *m = t->k == K_STRUCT ? t->membres : NULL;
    for (;;) {
        if (accolades && !attente && accepte("}")) break;
        Type *et; long d;
        if (accolades && !attente && (est(mot, "[") || est(mot, "."))) {
            if (accepte("[")) {
                if (t->k != K_TABLEAU) ERR_MOT(mot, "indice hors d'un tableau");
                i = constante_entiere(); exige("]");
                if (i < 0 || (t->n >= 0 && i >= t->n)) ERR_MOT(mot, "indice hors du tableau");
            } else {
                avance();
                if (t->k != K_STRUCT || !(m = membre_nomme(t, mot->t))) ERR_MOT(mot, "membre inconnu : %s", mot->t);
                avance();
            }
            if (!est(mot, "[") && !est(mot, ".")) exige("=");
        }
        if (t->k == K_TABLEAU) { if (t->n >= 0 && i >= t->n) ERR_MOT(mot, "trop d'elements"); et = t->base; d = decal + i * et->taille; }
        else { if (!m) ERR_MOT(mot, "trop d'elements"); et = m->type; d = decal + m->offset; }
        if (accolades && (est(mot, "[") || est(mot, "."))) init_liste(et, d, l, 0);          /* designations enchainees */
        else lit_init(et, d, l);
        if (t->k == K_TABLEAU) { if (++i > max) max = i; }
        else m = t->est_union ? NULL : m->s;
        if (accolades) { if (!accepte(",")) { exige("}"); break; } continue; }
        if (t->k == K_TABLEAU ? t->n >= 0 && i >= t->n : !m) break;
        if (!est(mot, ",") || est(mot->s, "}") || est(mot->s, "[") || est(mot->s, ".")) break;
        avance();
    }
    return max;
}
static long lit_init(Type *t, long decal, Liste *l)
{
    if (!attente && est(mot, "{")) {
        avance();
        if (!agregat(t)) { lit_init(t, decal, l); accepte(","); exige("}"); return 0; }
        return init_liste(t, decal, l, 1);
    }
    if (!attente && t->k == K_TABLEAU && t->base->k == K_CHAR && mot->genre == T_CHAINE) {
        Noeud *s = litteral_chaine();
        long n = s->type->n, garde = t->n >= 0 && t->n < n ? t->n : n;
        /* les octets sont relus dans les donnees en lecture seule */
        const unsigned char *o = sec[SEC_RO].p + syms[s->var->sym].valeur;
        for (long k = 0; k < garde; k++) element(l, decal + k, &t_char, constante((signed char)o[k], &t_char));
        return n;
    }
    if (!attente && t->k == K_TABLEAU && entier(t->base) && t->base->taille > 1 && mot->genre == T_CHAINE && type_large(mot->t)) {
        Noeud *s = litteral_chaine();
        long n = s->type->n, garde = t->n >= 0 && t->n < n ? t->n : n;
        const unsigned char *o = sec[SEC_RO].p + syms[s->var->sym].valeur;
        for (long k = 0; k < garde; k++) {
            unsigned c = 0;
            memcpy(&c, o + k * s->type->base->taille, s->type->base->taille);
            element(l, decal + k * t->base->taille, t->base, constante(c, t->base));
        }
        return n;
    }
    Noeud *e = attente;
    attente = NULL;
    if (t->k == K_TABLEAU) { attente = e; return init_liste(t, decal, l, 0); }
    if (!e) e = valeur(affectation());
    if (t->k == K_STRUCT) {
        if (e->type == t) { element(l, decal, t, e); return 0; }
        attente = e;
        return init_liste(t, decal, l, 0);
    }
    if (t->k == K_FLOTTANT) ERR_MOT(e->mot, "les nombres a virgule ne sont pas compiles par c17");
    exige_scalaire(e);
    element(l, decal, t, converti(e, t));
    return 0;
}
/* lit l'initialiseur de v ; complete la taille d'un tableau */
static Noeud *initialiseur(Var *v)
{
    Liste l = { { 0 }, NULL };
    l.fin = &l.tete;
    if (v->type->k == K_TABLEAU && v->type->n < 0) {
        long n = lit_init(v->type, 0, &l);
        v->type = tableau(v->type->base, n);
    } else lit_init(v->type, 0, &l);
    return l.tete.suite;
}
/* un objet a duree de vie statique */
static int en_statique;
static void emet_objet(Var *v, const char *nom, int global, int initialise)
{
    en_statique++;
    Noeud *elements = initialise ? initialiseur(v) : NULL;
    en_statique--;
    Type *t = v->type;
    if ((t->k == K_TABLEAU && t->n < 0) || (t->k == K_STRUCT && !t->complet)) {
        if (t->k != K_TABLEAU) ERR_MOT(mot, "%s : type incomplet", nom);
        v->type = t = tableau(t->base, 1);
    }
    int a = t->align < 1 ? 1 : t->align;
    if (v->sym < 0) v->sym = symbole(nom, SEC_AUCUNE, 0, 0, global);
    Symbole *s = &syms[v->sym];
    s->global = global; s->taille = t->taille;
    if (!elements) {
        taille_bss = (taille_bss + a - 1) / a * a;
        s->sec = SEC_BSS; s->valeur = taille_bss; taille_bss += t->taille ? t->taille : 1;
        return;
    }
    aligne(&sec[SEC_DON], a < 8 ? 8 : a);
    long base = sec[SEC_DON].n;
    octets(&sec[SEC_DON], NULL, t->taille);
    s->sec = SEC_DON; s->valeur = base;
    for (Noeud *i = elements; i; i = i->suite) {
        if (i->type->k == K_STRUCT) ERR_MOT(i->mot, "expression non constante");
        Var *cible = NULL;
        long x = evalue(i->g, &cible);
        if (cible) {
            if (i->type->taille != 8) ERR_MOT(i->mot, "adresse dans un objet trop petit");
            relocation(SEC_DON, base + i->val, R_64, symbole_de(cible), x);
            x = 0;
        }
        memcpy(sec[SEC_DON].p + base + i->val, &x, i->type->taille);
    }
}

/* ---------- instructions ---------- */
static void place_locale(Var *v);
static Noeud *litteral_compose(Type *t)
{
    Var *v = zalloc(sizeof *v);
    v->type = t; v->sym = -1;
    Noeud *n;
    if (en_statique || !*nom_fonction) {
        char nom[32];
        snprintf(nom, sizeof nom, ".Ll%d", compteur++);
        v->nom = copie(nom, strlen(nom));
        v->sym = symbole(nom, SEC_AUCUNE, 0, 0, 0);
        emet_objet(v, v->nom, 0, 1);
        n = noeud(N_VAR);
    } else {
        v->nom = copie("", 0); v->local = 1;
        Noeud *init = noeud(N_INIT);
        init->var = v; init->args = initialiseur(v);
        place_locale(v);
        n = noeud(N_LITTERAL);
        n->g = init;
    }
    n->var = v; n->type = v->type;
    return n;
}
static Noeud *selon_courant;
static int dans_boucle;
static struct marque { char *nom; int lbl, posee; struct marque *s; } *marques;
static struct marque *marque(const char *n)
{
    for (struct marque *m = marques; m; m = m->s) if (!strcmp(m->nom, n)) return m;
    struct marque *m = zalloc(sizeof *m);
    m->nom = copie(n, strlen(n)); m->lbl = etiquette_neuve(); m->s = marques;
    return marques = m;
}
static Var *variable_locale(const char *nom, Type *t)
{
    Var *v = declare(nom, t);
    v->local = 1;
    return v;
}
static void place_locale(Var *v)
{
    int a = v->type->align < 8 ? 8 : v->type->align;
    cadre = (cadre + v->type->taille + a - 1) / a * a;
    v->offset = -cadre;
}
static Noeud *instruction(void);
static Noeud *declaration_locale(void)
{
    Noeud tete = { 0 }, *f = &tete;
    int stockage = 0;
    Type *base = specificateurs(&stockage);
    int premier = 1;
    while (!accepte(";")) {
        if (!premier) exige(",");
        premier = 0;
        char *nom = NULL;
        Type *t = declarateur(base, &nom);
        accepte_attributs(NULL);
        if (!nom) ERR_MOT(mot, "nom attendu");
        if (stockage & S_TYPEDEF) { Var *v = declare(nom, t); v->typedef_ = 1; continue; }
        if (t->k == K_FONCTION) { Var *v = declare(nom, t); v->sym = -1; continue; }
        if (stockage & S_EXTERN) { declare(nom, t); continue; }
        if (stockage & S_STATIC) {
            char n[300];
            snprintf(n, sizeof n, "%.200s.%d", nom, compteur++);
            Var *v = declare(nom, t);
            v->sym = symbole(n, SEC_AUCUNE, 0, 0, 0);
            emet_objet(v, n, 0, accepte("="));
            continue;
        }
        if (t->k == K_TABLEAU && t->n < 0 && !est(mot, "=")) ERR_MOT(mot, "les tableaux de taille variable ne sont pas compiles par c17");
        Var *v = variable_locale(nom, t);
        Noeud *elements = NULL;
        int init = accepte("=");
        if (init) elements = initialiseur(v);
        if (v->type->k == K_STRUCT && !v->type->complet) ERR_MOT(mot, "%s : type incomplet", nom);
        place_locale(v);
        if (init) {
            Noeud *n = noeud(N_INIT);
            n->var = v; n->args = elements;
            Noeud *e = noeud(I_EXPR);
            e->g = n;
            f = f->suite = e;
        }
    }
    Noeud *b = noeud(I_BLOC);
    b->init = tete.suite;
    return b;
}
static Noeud *bloc(void)          /* "{" deja lu */
{
    Noeud tete = { 0 }, *f = &tete;
    entre();
    while (!accepte("}")) {
        if (mot->genre == T_FIN) ERR_MOT(mot, "« } » manquant");
        if (accepte("_Static_assert")) {
            exige("(");
            if (!constante_entiere()) ERR_MOT(mot, "assertion fausse");
            if (accepte(",")) avance();
            exige(")"); exige(";");
            continue;
        }
        f = f->suite = est_type(mot) && !est(mot->s, ":") ? declaration_locale() : instruction();
    }
    sort();
    Noeud *b = noeud(I_BLOC);
    b->init = tete.suite;
    return b;
}
static Noeud *condition_parentheses(void)
{
    exige("(");
    Noeud *c = valeur(expression());
    exige_scalaire(c);
    exige(")");
    return c;
}
static Noeud *instruction(void)
{
    Noeud *n;
    if (accepte("{")) return bloc();
    if (accepte(";")) return noeud(I_RIEN);
    if (accepte("if")) {
        n = noeud(I_SI);
        n->c = condition_parentheses();
        n->g = instruction();
        if (accepte("else")) n->d = instruction();
        return n;
    }
    if (accepte("while")) {
        n = noeud(I_POUR);
        n->c = condition_parentheses();
        dans_boucle++; n->g = instruction(); dans_boucle--;
        return n;
    }
    if (accepte("do")) {
        n = noeud(I_FAIRE);
        dans_boucle++; n->g = instruction(); dans_boucle--;
        exige("while");
        n->c = condition_parentheses();
        exige(";");
        return n;
    }
    if (accepte("for")) {
        n = noeud(I_POUR);
        exige("(");
        entre();
        if (est_type(mot)) n->init = declaration_locale();
        else if (!accepte(";")) { n->init = noeud(I_EXPR); n->init->g = expression(); exige(";"); }
        if (!est(mot, ";")) { n->c = valeur(expression()); exige_scalaire(n->c); }
        exige(";");
        if (!est(mot, ")")) n->pas = expression();
        exige(")");
        dans_boucle++; n->g = instruction(); dans_boucle--;
        sort();
        return n;
    }
    if (accepte("switch")) {
        n = noeud(I_SELON);
        n->c = condition_parentheses();
        n->c = converti(n->c, promu(n->c->type));
        Noeud *garde = selon_courant;
        selon_courant = n;
        n->g = instruction();
        selon_courant = garde;
        return n;
    }
    if (est(mot, "case") || est(mot, "default")) {
        if (!selon_courant) ERR_MOT(mot, "%s hors d'un switch", mot->t);
        n = noeud(I_CAS);
        n->lbl = etiquette_neuve();
        if (accepte("case")) {
            n->val = tronque(constante_entiere(), selon_courant->c->type);
            if (est(mot, "...")) ERR_MOT(mot, "les intervalles de case ne sont pas compiles par c17");
            for (Noeud *c = selon_courant->cas; c; c = c->cas_suivant) if (c->val == n->val) ERR_MOT(n->mot, "case en double");
            n->cas_suivant = selon_courant->cas; selon_courant->cas = n;
        } else { avance(); if (selon_courant->defaut) ERR_MOT(n->mot, "default en double"); selon_courant->defaut = n; }
        exige(":");
        n->g = est(mot, "}") ? noeud(I_RIEN) : instruction();
        return n;
    }
    if (accepte("break")) { if (!dans_boucle && !selon_courant) ERR_MOT(mot, "break hors d'une boucle"); exige(";"); return noeud(I_SORTIR); }
    if (accepte("continue")) { if (!dans_boucle) ERR_MOT(mot, "continue hors d'une boucle"); exige(";"); return noeud(I_CONTINUER); }
    if (accepte("return")) {
        n = noeud(I_RETOUR);
        Type *r = fonction_courante->type->base;
        if (!accepte(";")) {
            Noeud *e = valeur(expression());
            if (r->k == K_VOID) n->g = e;
            else if (r->k == K_STRUCT) { if (e->type != r) ERR_MOT(n->mot, "structures de types differents"); n->g = e; }
            else { exige_scalaire(e); n->g = converti(e, r); }
            exige(";");
        }
        return n;
    }
    if (accepte("goto")) {
        n = noeud(I_ALLER);
        if (mot->genre != T_IDENT) ERR_MOT(mot, "etiquette attendue");
        n->nom = mot->t; n->lbl = marque(mot->t)->lbl;
        avance(); exige(";");
        return n;
    }
    if (mot->genre == T_IDENT && est(mot->s, ":")) {
        struct marque *m = marque(mot->t);
        if (m->posee) ERR_MOT(mot, "etiquette en double : %s", mot->t);
        m->posee = 1;
        avance(); avance();
        n = noeud(I_MARQUE);
        n->lbl = m->lbl;
        n->g = est(mot, "}") ? noeud(I_RIEN) : instruction();
        return n;
    }
    if (est(mot, "__asm__") || est(mot, "asm")) ERR_MOT(mot, "l'assembleur en ligne n'est pas compile par c17");
    n = noeud(I_EXPR);
    n->g = expression();
    exige(";");
    return n;
}
static int lbl_sortie, lbl_reprise, lbl_retour;
static long pointeur_resultat;
static void execute(Noeud *n)
{
    if (!n) return;
    int sortie = lbl_sortie, reprise = lbl_reprise;
    switch (n->genre) {
    case I_RIEN: return;
    case I_EXPR: genere(n->g); return;
    case I_BLOC: for (Noeud *i = n->init; i; i = i->suite) execute(i); return;
    case I_SI: {
        int sinon = etiquette_neuve(), fin = etiquette_neuve();
        genere(n->c); teste(); saut(0x84, sinon);
        execute(n->g); saut(0xE9, fin);
        ici(sinon); execute(n->d); ici(fin);
        return;
    }
    case I_POUR: {
        int debut = etiquette_neuve();
        lbl_sortie = etiquette_neuve(); lbl_reprise = etiquette_neuve();
        execute(n->init);
        ici(debut);
        if (n->c) { genere(n->c); teste(); saut(0x84, lbl_sortie); }
        execute(n->g);
        ici(lbl_reprise);
        if (n->pas) genere(n->pas);
        saut(0xE9, debut);
        ici(lbl_sortie);
        break;
    }
    case I_FAIRE: {
        int debut = etiquette_neuve();
        lbl_sortie = etiquette_neuve(); lbl_reprise = etiquette_neuve();
        ici(debut);
        execute(n->g);
        ici(lbl_reprise);
        genere(n->c); teste(); saut(0x85, debut);
        ici(lbl_sortie);
        break;
    }
    case I_SELON:
        lbl_sortie = etiquette_neuve();
        genere(n->c);
        for (Noeud *c = n->cas; c; c = c->cas_suivant) {
            if (c->val >= -0x80000000L && c->val <= 0x7fffffffL) { o2(0x48, 0x3D); d32(c->val); }
            else { o2(0x48, 0xBF); octets(&sec[SEC_CODE], &c->val, 8); o3(0x48, 0x39, 0xF8); }
            saut(0x84, c->lbl);
        }
        saut(0xE9, n->defaut ? n->defaut->lbl : lbl_sortie);
        execute(n->g);
        ici(lbl_sortie);
        break;
    case I_CAS: case I_MARQUE: ici(n->lbl); execute(n->g); return;
    case I_SORTIR: saut(0xE9, lbl_sortie); return;
    case I_CONTINUER: saut(0xE9, lbl_reprise); return;
    case I_ALLER: saut(0xE9, n->lbl); return;
    case I_RETOUR:
        if (n->g) genere(n->g);
        if (n->g && n->g->type->k == K_STRUCT && fonction_courante->type->base->k == K_STRUCT) {
            Type *t = n->g->type;
            if (t->taille > 16) {
                o3(0x48, 0x8B, 0xBD); d32(pointeur_resultat);      /* mov rdi,[rbp+p] */
                copie_bloc(t->taille);
            } else {
                long c = reserve_cadre(16);
                lea_local(7, c); copie_bloc(t->taille);
                o3(0x48, 0x8B, 0x95); d32(c + 8);                  /* rdx */
                o3(0x48, 0x8B, 0x85); d32(c);                      /* rax */
            }
        }
        saut(0xE9, lbl_retour);
        return;
    default: ERR_MOT(n->mot, "instruction non compilee");
    }
    lbl_sortie = sortie; lbl_reprise = reprise;
}

/* ---------- fonctions et unite de traduction ---------- */
static void fonction(Var *v, char *nom, Type *t, int statique)
{
    fonction_courante = v; nom_fonction = nom;
    cadre = 0; marques = NULL; va_zone = 0; va_gp = va_pile = 0;
    Var *params[64];
    int reg = 0, premier[64];
    long pile = 0;
    pointeur_resultat = 0;
    if (t->base->k == K_STRUCT && t->base->taille > 16) { cadre += 8; pointeur_resultat = -cadre; reg = 1; }
    entre();
    for (int i = 0; i < t->nparams; i++) {
        Type *pt = t->params[i];
        if (!t->noms[i]) ERR_MOT(mot, "parametre sans nom");
        if (pt->k == K_FLOTTANT) ERR_MOT(mot, "les nombres a virgule ne sont pas compiles par c17");
        if (pt->k == K_STRUCT && !pt->complet) ERR_MOT(mot, "parametre de type incomplet");
        params[i] = variable_locale(t->noms[i], pt);
        long ou = 0;
        premier[i] = place_argument(pt, &reg, &pile, &ou);
        if (premier[i] < 0) params[i]->offset = 16 + ou;
        else { cadre += pt->k == K_STRUCT ? (pt->taille + 7) / 8 * 8 : 8; params[i]->offset = -cadre; }
    }
    if (t->variadique && !t->ancien) {
        cadre += 48; va_zone = -cadre;
        va_gp = reg;
        va_pile = pile;
    }
    exige("{");
    Noeud *corps = bloc();
    sort();
    for (struct marque *m = marques; m; m = m->s) if (!m->posee) ERR_MOT(mot, "etiquette absente : %s", m->nom);

    aligne(&sec[SEC_CODE], 16);
    long debut = sec[SEC_CODE].n;
    o1(0x55); o3(0x48, 0x89, 0xE5);
    o3(0x48, 0x81, 0xEC); long taille_cadre = sec[SEC_CODE].n; d32(0);
    static const unsigned char reg_[6][2] = { { 0x48, 0xBD }, { 0x48, 0xB5 }, { 0x48, 0x95 }, { 0x48, 0x8D }, { 0x4C, 0x85 }, { 0x4C, 0x8D } };
    if (pointeur_resultat) { o3(reg_[0][0], 0x89, reg_[0][1]); d32(pointeur_resultat); }
    for (int i = 0; i < t->nparams; i++) {
        if (premier[i] < 0) continue;
        o3(reg_[premier[i]][0], 0x89, reg_[premier[i]][1]); d32(params[i]->offset);
        if (t->params[i]->k == K_STRUCT && t->params[i]->taille > 8) { o3(reg_[premier[i] + 1][0], 0x89, reg_[premier[i] + 1][1]); d32(params[i]->offset + 8); }
    }
    if (va_zone) for (int i = 0; i < 6; i++) { o3(reg_[i][0], 0x89, reg_[i][1]); d32(va_zone + 8 * i); }
    lbl_retour = etiquette_neuve();
    profondeur = 0;
    execute(corps);
    if (!strcmp(nom, "main")) o2(0x31, 0xC0);
    ici(lbl_retour);
    o2(0xC9, 0xC3);
    resout_sauts();
    int reserve = (cadre + 15) & ~15;
    memcpy(sec[SEC_CODE].p + taille_cadre, &reserve, 4);
    Symbole *s = &syms[symbole_de(v)];
    if (s->sec != SEC_AUCUNE) ERR_MOT(mot, "redefinition de %s", nom);
    s->sec = SEC_CODE; s->valeur = debut; s->taille = sec[SEC_CODE].n - debut; s->global = !statique;
    nom_fonction = "";
}
static void unite(Mot *m)
{
    mot = m;
    portee = NULL; entre();
    Var *va = declare("__builtin_va_list_inutile", &t_int);
    va->typedef_ = 1;
    while (mot->genre != T_FIN) {
        if (accepte(";")) continue;
        if (accepte("_Static_assert")) {
            exige("(");
            if (!constante_entiere()) ERR_MOT(mot, "assertion fausse");
            if (accepte(",")) avance();
            exige(")"); exige(";");
            continue;
        }
        if (!est_type(mot)) ERR_MOT(mot, "declaration attendue avant « %s »", mot->t);
        int stockage = 0;
        Type *base = specificateurs(&stockage);
        int premier = 1;
        while (!accepte(";")) {
            if (!premier) exige(",");
            char *nom = NULL;
            Type *t = declarateur(base, &nom);
            accepte_attributs(NULL);
            if (!nom) ERR_MOT(mot, "nom attendu");
            if (stockage & S_TYPEDEF) { Var *v = declare(nom, t); v->typedef_ = 1; premier = 0; continue; }
            Var *v = cherche_var(nom);
            if (!v || v->typedef_ || v->enum_) { v = declare(nom, t); v->valeur = !!(stockage & S_STATIC); }
            else if (t->k != K_TABLEAU || t->n >= 0) v->type = t;
            int statique = (stockage & S_STATIC) || v->valeur;          /* le premier "static" reste */
            if (t->k == K_FONCTION) {
                if (premier && est(mot, "{")) { if (v->sym < 0) v->sym = symbole(nom, SEC_AUCUNE, 0, 0, !statique); fonction(v, nom, t, statique); break; }
                if (statique && v->sym < 0) v->sym = symbole(nom, SEC_AUCUNE, 0, 0, 0);
                premier = 0;
                continue;
            }
            premier = 0;
            int init = accepte("=");
            if (init) emet_objet(v, nom, !statique, 1);
            else if (!(stockage & S_EXTERN) && (v->sym < 0 || syms[v->sym].sec == SEC_AUCUNE)) emet_objet(v, nom, !statique, 0);
        }
    }
}
