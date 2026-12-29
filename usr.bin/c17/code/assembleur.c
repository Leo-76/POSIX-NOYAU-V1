/* ---------- assembleur en ligne ---------- */
/* asm [volatile] ( "texte" [: sorties [: entrees [: registres abimes]]] ) ; contraintes r q g a b c d S D
   m i n, = + &, et un numero de sortie */
enum { A_REG, A_MEM, A_IMM };
typedef struct {
    char *nom, *contrainte;
    Noeud *e;                   /* l'objet (sorties et m) ou la valeur */
    int genre, sortie, lue, reg, lie;          /* lie : la sortie dont une entree prend le registre */
    long val, adresse, valeur;  /* constante ; places dans le cadre */
} Operande_asm;
struct assembleur { char *texte; Operande_asm op[30]; int n, nsorties, etendu; unsigned abimes; };

static const char *const registres_asm[16][4] = {
    { "al", "ax", "eax", "rax" }, { "cl", "cx", "ecx", "rcx" }, { "dl", "dx", "edx", "rdx" }, { "bl", "bx", "ebx", "rbx" },
    { "spl", "sp", "esp", "rsp" }, { "bpl", "bp", "ebp", "rbp" }, { "sil", "si", "esi", "rsi" }, { "dil", "di", "edi", "rdi" },
    { "r8b", "r8w", "r8d", "r8" }, { "r9b", "r9w", "r9d", "r9" }, { "r10b", "r10w", "r10d", "r10" }, { "r11b", "r11w", "r11d", "r11" },
    { "r12b", "r12w", "r12d", "r12" }, { "r13b", "r13w", "r13d", "r13" }, { "r14b", "r14w", "r14d", "r14" }, { "r15b", "r15w", "r15d", "r15" },
};
static char *chaine_asm(void)
{
    if (mot->genre != T_CHAINE) ERR_MOT(mot, "chaine attendue");
    char *s = calloc(1, 1);
    size_t n = 0;
    while (mot->genre == T_CHAINE) {
        const char *p = strchr(mot->t, '"') + 1, *fin = mot->t + strlen(mot->t) - 1;
        s = realloc(s, n + (fin - p) + 1);
        while (p < fin) s[n++] = echappement(&p);
        s[n] = 0;
        avance();
    }
    return s;
}
static void operande_asm(struct assembleur *a, int sortie)
{
    if (a->n >= 30) ERR_MOT(mot, "trop d'operandes");
    Operande_asm *o = &a->op[a->n];
    o->sortie = sortie; o->lie = -1; o->reg = -1;
    if (accepte("[")) { o->nom = mot->t; avance(); exige("]"); }
    Mot *m = mot;
    o->contrainte = chaine_asm();
    const char *c = o->contrainte;
    if (sortie) {
        if (*c != '=' && *c != '+') ERR_MOT(m, "une sortie commence par = ou +");
        o->lue = *c++ == '+';
    }
    while (*c == '&' || *c == '%') c++;
    if (isdigit((unsigned char)*c) && !sortie) { o->lie = atoi(c); if (o->lie >= a->nsorties || a->op[o->lie].genre != A_REG) ERR_MOT(m, "contrainte %s impossible", o->contrainte); }
    else if (strchr(c, 'r') || strchr(c, 'q') || strchr(c, 'g') || strchr(c, 'Q')) o->genre = A_REG;
    else if (*c && strchr("abcdSD", *c) && !c[1]) o->reg = *c == 'a' ? 0 : *c == 'c' ? 1 : *c == 'd' ? 2 : *c == 'b' ? 3 : *c == 'S' ? 6 : 7;
    else if (*c == 'm') o->genre = A_MEM;
    else if ((*c == 'i' || *c == 'n') && !sortie) o->genre = A_IMM;
    else ERR_MOT(m, "contrainte non compilee par c17 : %s", o->contrainte);
    exige("(");
    Noeud *e = expression();
    exige(")");
    if (sortie || o->genre == A_MEM) {
        if (sortie) modifiable(e);
        else if (!(e->genre == N_VAR || e->genre == N_DEREF || e->genre == N_MEMBRE || e->genre == N_LITTERAL)) ERR_MOT(m, "m demande un objet");
        if (champ(e) && o->genre == A_MEM) ERR_MOT(m, "adresse d'un champ de bits");
    } else e = valeur(e);
    if (o->genre == A_IMM) o->val = evalue(e, NULL);
    else if (o->genre == A_REG && (!scalaire(e->type) || etendu(e->type))) ERR_MOT(m, "valeur scalaire attendue");
    o->e = e;
    a->n++;
    if (sortie) a->nsorties++;
}
static Noeud *lit_assembleur(void)
{
    Noeud *n = noeud(I_ASM);
    struct assembleur *a = n->as = zalloc(sizeof *a);
    avance();
    while (accepte("volatile") || accepte("__volatile__") || accepte("inline")) { }
    if (est(mot, "goto")) ERR_MOT(mot, "asm goto n'est pas compile par c17");
    exige("(");
    a->texte = chaine_asm();
    int partie = 0;
    while (!accepte(")")) {
        if (accepte(":")) partie++;
        else ERR_MOT(mot, "« : » ou « ) » attendu dans asm");
        a->etendu = 1;
        if (partie > 3) ERR_MOT(mot, "trop de parties dans asm");
        if (est(mot, ":") || est(mot, ")")) continue;
        do {
            if (partie < 3) { operande_asm(a, partie == 1); continue; }
            Mot *m = mot;
            const char *r = chaine_asm();
            if (*r == '%') r++;
            if (!strcmp(r, "cc") || !strcmp(r, "memory") || !strncmp(r, "xmm", 3)) continue;
            int i = 0, k = 4;
            for (; i < 16; i++) { for (k = 0; k < 4 && strcmp(r, registres_asm[i][k]); k++) { } if (k < 4) break; }
            if (i == 16 || i == 4 || i == 5) ERR_MOT(m, "registre abime non gere : %s", r);
            a->abimes |= 1u << i;
        } while (accepte(","));
    }
    exige(";");
    /* les registres : ceux que la contrainte impose, puis les autres */
    static const int ordre[] = { 6, 7, 8, 9, 10, 11, 2, 1, 0, 3, 12, 13, 14, 15 };
    unsigned pris = a->abimes;
    for (int i = 0; i < a->n; i++) if (a->op[i].reg >= 0) {
        unsigned bit = 1u << a->op[i].reg, avant = 0;
        for (int k = 0; k < i; k++) if (a->op[k].reg == a->op[i].reg && !(a->op[k].sortie && !a->op[i].sortie && !a->op[k].lue)) avant = 1;
        if (avant || (a->abimes & bit)) ERR_MOT(n->mot, "registre demande deux fois dans asm");
        pris |= bit;
    }
    for (int i = 0; i < a->n; i++) {
        Operande_asm *o = &a->op[i];
        if (o->lie >= 0) { o->reg = a->op[o->lie].reg; o->genre = A_REG; continue; }
        if (o->genre == A_IMM || o->reg >= 0) continue;
        int k = 0;
        while (k < 14 && (pris & 1u << ordre[k])) k++;
        if (k == 14) ERR_MOT(n->mot, "plus de registre libre pour asm");
        o->reg = ordre[k]; pris |= 1u << o->reg;
    }
    return n;
}
static void registre_cadre(int code, int r, long d)          /* 89 : range r ; 8B : charge r */
{
    o3(r >= 8 ? 0x4C : 0x48, code, 0x85 | (r & 7) << 3); d32(d);
}
/* %0, %[nom], avec les lettres b w k q (taille) et c (constante nue) */
static char *remplace(struct assembleur *a, Mot *m)
{
    size_t n = 0, cap = 256;
    char *s = malloc(cap);
    for (const char *p = a->texte; *p; ) {
        if (n + 64 > cap) s = realloc(s, cap *= 2);
        if (*p != '%' || !a->etendu) { s[n++] = *p++; continue; }
        p++;
        if (*p == '%') { s[n++] = *p++; continue; }
        int lettre = 0, i = -1;
        if (*p && strchr("bwkqc", *p)) lettre = *p++;
        if (isdigit((unsigned char)*p)) for (i = 0; isdigit((unsigned char)*p); p++) i = 10 * i + *p - '0';
        else if (*p == '[') {
            const char *f = strchr(++p, ']');
            for (int k = 0; f && k < a->n; k++) if (a->op[k].nom && (long)strlen(a->op[k].nom) == f - p && !strncmp(a->op[k].nom, p, f - p)) i = k;
            p = f ? f + 1 : p;
        }
        if (i < 0 || i >= a->n) ERR_MOT(m, "operande inconnu dans le texte de asm");
        Operande_asm *o = &a->op[i];
        if (o->genre == A_IMM) n += snprintf(s + n, 40, lettre == 'c' ? "%ld" : "$%ld", o->val);
        else if (o->genre == A_MEM) n += snprintf(s + n, 40, "(%%%s)", registres_asm[o->reg][3]);
        else {
            int t = o->e->type->taille;
            int k = lettre == 'b' ? 0 : lettre == 'w' ? 1 : lettre == 'k' ? 2 : lettre == 'q' ? 3 : t == 1 ? 0 : t == 2 ? 1 : t == 4 ? 2 : 3;
            n += snprintf(s + n, 40, "%%%s", registres_asm[o->reg][k]);
        }
    }
    s[n] = 0;
    return s;
}
static void emet_assembleur(Noeud *x)
{
    struct assembleur *a = x->as;
    unsigned char *code;
    long taille;
    RelocAsm *r;
    int nr;
    assemble_texte(remplace(a, x->mot), &code, &taille, &r, &nr);
    /* d'abord les adresses et les valeurs, dans le cadre */
    for (int i = 0; i < a->n; i++) {
        Operande_asm *o = &a->op[i];
        if (o->genre == A_IMM) continue;
        o->valeur = reserve_cadre(8);
        if (o->sortie || o->genre == A_MEM) {
            o->adresse = reserve_cadre(8);
            adresse(o->e); registre_cadre(0x89, 0, o->adresse);
            if (o->genre == A_MEM) registre_cadre(0x89, 0, o->valeur);
            else if (o->lue) { if (champ(o->e)) charge_champ(o->e->membre); else charge(o->e->type); registre_cadre(0x89, 0, o->valeur); }
        } else { genere(o->e); registre_cadre(0x89, 0, o->valeur); }
    }
    /* rbx et r12 a r15 sont a l'appelant */
    unsigned utilises = a->abimes;
    for (int i = 0; i < a->n; i++) if (a->op[i].genre != A_IMM) utilises |= 1u << a->op[i].reg;
    utilises &= 1u << 3 | 15u << 12;
    long garde[16];
    for (int i = 0; i < 16; i++) if (utilises & 1u << i) { garde[i] = reserve_cadre(8); registre_cadre(0x89, i, garde[i]); }
    for (int i = 0; i < a->n; i++) {
        Operande_asm *o = &a->op[i];
        if (o->genre == A_MEM || (o->genre == A_REG && (!o->sortie || o->lue))) registre_cadre(0x8B, o->reg, o->valeur);
    }
    long debut = sec[SEC_CODE].n;
    octets(&sec[SEC_CODE], code, taille);
    for (int i = 0; i < nr; i++) {
        Var *v = cherche_var(r[i].nom);
        int sym = v && !v->local && !v->typedef_ && !v->enum_ ? symbole_de(v) : symbole(r[i].nom, SEC_AUCUNE, 0, 0, 1);
        relocation(SEC_CODE, debut + r[i].ou, r[i].type, sym, r[i].ajout);
    }
    for (int i = 0; i < a->nsorties; i++) if (a->op[i].genre == A_REG) registre_cadre(0x89, a->op[i].reg, a->op[i].valeur);
    for (int i = 0; i < 16; i++) if (utilises & 1u << i) registre_cadre(0x8B, i, garde[i]);
    for (int i = 0; i < a->nsorties; i++) {
        Operande_asm *o = &a->op[i];
        if (o->genre != A_REG) continue;
        registre_cadre(0x8B, 0, o->adresse); pousse();
        registre_cadre(0x8B, 0, o->valeur);
        if (champ(o->e)) range_champ(o->e->membre); else { normalise(o->e->type); range(o->e->type); }
    }
}
