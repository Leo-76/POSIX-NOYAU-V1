/* as [-o sortie] [fichier ...] : lit l'assembleur, ecrit un objet ELF64 relogeable.
   Les sauts sont toujours longs (rel32). */
#include "as.h"

#define NSEC 32
Section sections[NSEC];
int nsections, courante;
Symbole *symboles;
int nsymboles;
static int capsymboles, ligne;
static const char *fichier = "-";
/* les references a resoudre quand toutes les etiquettes sont connues */
typedef struct { int sec, type, sym, ligne; size_t ou; long ajout; } Ref;
static Ref *refs;
static int nrefs, caprefs;
static int compte_local[100];                              /* etiquettes numeriques deja vues */

void erreur(const char *msg, const char *detail)
{
    fprintf(stderr, "as: %s:%d: %s%s%s\n", fichier, ligne, msg, detail ? " : " : "", detail ? detail : "");
    exit(1);
}
static void *zone(void *p, size_t n)
{
    if (!(p = realloc(p, n ? n : 1))) erreur("memoire insuffisante", NULL);
    return p;
}
void octets(Tampon *t, const void *p, size_t n)
{
    if (t->n + n > t->cap) t->p = zone(t->p, t->cap = (t->n + n) * 2 + 64);
    if (p) memcpy(t->p + t->n, p, n);
    else memset(t->p + t->n, 0, n);
    t->n += n;
}
static size_t position(void) { Section *s = &sections[courante]; return s->type == 8 ? s->taille : s->t.n; }
void octet(int v)
{
    unsigned char c = v;
    Section *s = &sections[courante];
    if (s->type == 8) { if (c) erreur("donnee non nulle dans .bss", NULL); s->taille++; }
    else octets(&s->t, &c, 1);
}
void valeur_n(long v, int n) { for (int i = 0; i < n; i++) octet(v >> (8 * i)); }
int section(const char *nom, unsigned flags, unsigned type)
{
    for (int i = 0; i < nsections; i++) if (!strcmp(sections[i].nom, nom)) return i;
    if (nsections == NSEC) erreur("trop de sections", NULL);
    sections[nsections] = (Section){ .nom = strdup(nom), .flags = flags, .type = type, .align = flags & 4 ? 16 : 8 };
    return nsections++;
}
int symbole(const char *nom)
{
    for (int i = 0; i < nsymboles; i++) if (!strcmp(symboles[i].nom, nom)) return i;
    if (nsymboles == capsymboles) symboles = zone(symboles, (capsymboles = capsymboles * 2 + 128) * sizeof *symboles);
    symboles[nsymboles] = (Symbole){ .nom = strdup(nom), .sec = -1 };
    return nsymboles++;
}
void relocation(int type, int sym, long ajout)
{
    if (nrefs == caprefs) refs = zone(refs, (caprefs = caprefs * 2 + 128) * sizeof *refs);
    refs[nrefs++] = (Ref){ courante, type, sym, ligne, position(), ajout };
}
static int debut_nom(int c) { return isalpha(c) || c == '_' || c == '.'; }
static int suite_nom(int c) { return isalnum(c) || c == '_' || c == '.' || c == '$'; }
static const char *blancs(const char *s) { while (*s == ' ' || *s == '\t') s++; return s; }
static int caractere(const char **s)
{
    int c = (unsigned char)*(*s)++;
    if (c != '\\') return c;
    c = (unsigned char)*(*s)++;
    if (c >= '0' && c <= '7') {
        int v = c - '0';
        for (int i = 0; i < 2 && **s >= '0' && **s <= '7'; i++) v = 8 * v + *(*s)++ - '0';
        return v;
    }
    return c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == '0' ? 0 : c == 'b' ? '\b' : c == 'f' ? '\f' : c;
}
static void nom_local(char *t, int chiffre, int rang) { sprintf(t, ".L%d\x02%d", chiffre, rang); }
/* somme de nombres et d'au plus un symbole ; a - b : deux etiquettes d'une meme section */
int expression(const char **ps, Expr *e)
{
    const char *s = blancs(*ps);
    int signe = 1, vu = 0;
    e->n = 0; e->sym = -1;
    for (;;) {
        s = blancs(s);
        while (*s == '-' || *s == '+') { if (*s == '-') signe = -signe; s = blancs(s + 1); }
        int sym = -1;
        if (isdigit((unsigned char)*s)) {
            if ((s[1] == 'f' || s[1] == 'b') && !suite_nom((unsigned char)s[2])) {
                char t[32];
                int c = *s - '0', rang = compte_local[c] + (s[1] == 'f');
                nom_local(t, c, rang);
                sym = symbole(t);
                s += 2;
            } else {
                char *fin;
                e->n += signe * (long)strtoul(s, &fin, 0);
                s = fin;
            }
        } else if (*s == '\'') {
            s++;
            e->n += signe * caractere(&s);
            if (*s == '\'') s++;
        } else if (debut_nom((unsigned char)*s)) {
            char t[256];
            int n = 0;
            while (suite_nom((unsigned char)*s) && n < 255) t[n++] = *s++;
            t[n] = 0;
            sym = symbole(t);
        } else if (!vu) return 0;
        else erreur("expression incomplete", NULL);
        if (sym >= 0) {
            if (symboles[sym].sec == -2) e->n += signe * symboles[sym].valeur;
            else if (signe > 0 && e->sym < 0) e->sym = sym;
            else if (signe < 0 && e->sym >= 0 && symboles[sym].sec >= 0 && symboles[sym].sec == symboles[e->sym].sec) {
                e->n += symboles[e->sym].valeur - symboles[sym].valeur;
                e->sym = -1;
            } else erreur("expression non geree", symboles[sym].nom);
        }
        vu = 1;
        s = blancs(s);
        if (*s != '+' && *s != '-') break;
        signe = 1;
    }
    *ps = s;
    return 1;
}
static const char *const noms64[] = { "rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi" };
static int registre(const char **ps, Operande *o)
{
    const char *s = *ps;
    if (*s != '%') erreur("registre attendu", s);
    s++;
    char t[8];
    int n = 0;
    while (isalnum((unsigned char)*s) && n < 7) t[n++] = *s++;
    t[n] = 0;
    *ps = s;
    o->genre = O_REG;
    if (!strcmp(t, "rip")) { o->reg = 16; o->taille = 8; return 1; }
    if (!strncmp(t, "xmm", 3)) { o->genre = O_XMM; o->reg = atoi(t + 3); o->taille = 16; return o->reg < 16; }
    static const char *const n32[] = { "eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi" };
    static const char *const n16[] = { "ax", "cx", "dx", "bx", "sp", "bp", "si", "di" };
    static const char *const n8[] = { "al", "cl", "dl", "bl", "spl", "bpl", "sil", "dil" };
    for (int i = 0; i < 8; i++) {
        o->reg = i;
        if (!strcmp(t, noms64[i])) return o->taille = 8;
        if (!strcmp(t, n32[i])) return o->taille = 4;
        if (!strcmp(t, n16[i])) return o->taille = 2;
        if (!strcmp(t, n8[i])) return o->taille = 1;
    }
    static const char *const hauts[] = { "ah", "ch", "dh", "bh" };
    for (int i = 0; i < 4; i++) if (!strcmp(t, hauts[i])) { o->reg = 4 + i; o->haut = 1; return o->taille = 1; }
    if (t[0] == 'r' && isdigit((unsigned char)t[1])) {
        char *fin;
        o->reg = strtol(t + 1, &fin, 10);
        o->taille = !*fin ? 8 : *fin == 'd' ? 4 : *fin == 'w' ? 2 : *fin == 'b' ? 1 : 0;
        if (o->reg >= 8 && o->reg < 16 && o->taille) return 1;
    }
    erreur("registre inconnu", t);
    return 0;
}
static void operande(const char *s, Operande *o)
{
    memset(o, 0, sizeof *o);
    o->base = o->index = -1; o->echelle = 1; o->e.sym = -1;
    s = blancs(s);
    if (*s == '*') o->etoile = 1, s = blancs(s + 1);
    int etoile = o->etoile;
    if (*s == '%') { registre(&s, o); o->etoile = etoile; }
    else if (*s == '$') {
        s++;
        o->genre = O_IMM;
        if (!expression(&s, &o->e)) erreur("valeur attendue apres $", NULL);
    } else {
        o->genre = O_MEM;
        if (*s != '(' && !expression(&s, &o->e)) erreur("operande illisible", s);
        s = blancs(s);
        if (*s == '(') {
            Operande r;
            s = blancs(s + 1);
            if (*s == '%') { registre(&s, &r); if (r.reg == 16) o->rip = 1; else o->base = r.reg; }
            s = blancs(s);
            if (*s == ',') {
                s = blancs(s + 1);
                if (*s == '%') { registre(&s, &r); o->index = r.reg; if (r.reg == 4) erreur("%rsp ne peut pas etre un index", NULL); }
                s = blancs(s);
                if (*s == ',') { s = blancs(s + 1); o->echelle = strtol(s, (char **)&s, 10); }
            }
            s = blancs(s);
            if (*s++ != ')') erreur("parenthese manquante", NULL);
        }
    }
    if (*blancs(s)) erreur("reste apres l'operande", s);
}
static void definit(const char *nom)
{
    int i = symbole(nom);
    if (symboles[i].sec != -1) erreur("etiquette definie deux fois", nom);
    symboles[i].sec = courante;
    symboles[i].valeur = position();
}
static void remplit(size_t n, int v) { while (n--) octet(v); }
static void directive(const char *d, const char *s)
{
    Expr e;
    int taille = !strcmp(d, ".byte") ? 1 : !strcmp(d, ".word") || !strcmp(d, ".short") || !strcmp(d, ".value") ? 2
               : !strcmp(d, ".long") || !strcmp(d, ".int") ? 4 : !strcmp(d, ".quad") ? 8 : 0;
    if (taille) {
        do {
            if (!expression(&s, &e)) erreur("valeur attendue", d);
            if (e.sym >= 0) {
                if (taille < 4) erreur("adresse trop grande pour la place", d);
                relocation(taille == 8 ? R_64 : R_32, e.sym, e.n);
                e.n = 0;
            }
            valeur_n(e.n, taille);
            s = blancs(s);
        } while (*s == ',' && s++);
    } else if (!strcmp(d, ".ascii") || !strcmp(d, ".asciz") || !strcmp(d, ".string")) {
        do {
            s = blancs(s);
            if (*s++ != '"') erreur("chaine attendue", d);
            while (*s && *s != '"') octet(caractere(&s));
            if (*s++ != '"') erreur("chaine non fermee", NULL);
            if (strcmp(d, ".ascii")) octet(0);
            s = blancs(s);
        } while (*s == ',' && s++);
    } else if (!strcmp(d, ".zero") || !strcmp(d, ".skip") || !strcmp(d, ".space")) {
        long v = 0;
        if (!expression(&s, &e) || e.n < 0) erreur("taille attendue", d);
        long n = e.n;
        s = blancs(s);
        if (*s == ',') { s++; if (expression(&s, &e)) v = e.n; }
        remplit(n, v);
    } else if (!strcmp(d, ".align") || !strcmp(d, ".balign") || !strcmp(d, ".p2align")) {
        if (!expression(&s, &e) || e.n < 0) erreur("alignement attendu", NULL);
        unsigned long a = !strcmp(d, ".p2align") ? 1UL << e.n : (unsigned long)e.n;
        if (a & (a - 1) || a > 4096) erreur("alignement non gere", NULL);
        if (a > sections[courante].align) sections[courante].align = a;
        if (a) while (position() % a) octet(sections[courante].flags & 4 ? 0x90 : 0);
    } else if (!strcmp(d, ".text")) courante = section(".text", 6, 1);
    else if (!strcmp(d, ".data")) courante = section(".data", 3, 1);
    else if (!strcmp(d, ".bss")) courante = section(".bss", 3, 8);
    else if (!strcmp(d, ".section")) {
        char nom[64];
        int n = 0;
        s = blancs(s);
        while (*s && *s != ',' && *s != ' ' && n < 63) nom[n++] = *s++;
        nom[n] = 0;
        unsigned flags = !strncmp(nom, ".text", 5) ? 6 : !strncmp(nom, ".data", 5) || !strncmp(nom, ".bss", 4) ? 3 : 2;
        const char *q = strchr(s, '"');
        if (q) {
            flags = 0;
            for (q++; *q && *q != '"'; q++) flags |= *q == 'a' ? 2 : *q == 'w' ? 1 : *q == 'x' ? 4 : 0;
        }
        courante = section(nom, flags, !strncmp(nom, ".bss", 4) ? 8 : 1);
    } else if (!strcmp(d, ".globl") || !strcmp(d, ".global") || !strcmp(d, ".weak")) {
        do {
            if (!expression(&s, &e) || e.sym < 0) erreur("nom attendu", d);
            symboles[e.sym].global = d[1] == 'w' ? 2 : 1;
            s = blancs(s);
        } while (*s == ',' && s++);
    } else if (!strcmp(d, ".set") || !strcmp(d, ".equ") || !strcmp(d, ".comm")) {
        char nom[256];
        int n = 0;
        s = blancs(s);
        while (suite_nom((unsigned char)*s) && n < 255) nom[n++] = *s++;
        nom[n] = 0;
        s = blancs(s);
        if (!n || *s++ != ',' || !expression(&s, &e) || e.sym >= 0) erreur("usage : nom, nombre", d);
        int i = symbole(nom);
        if (!strcmp(d, ".comm")) {                          /* reserve dans .bss */
            int avant = courante;
            courante = section(".bss", 3, 8);
            while (position() % 16) octet(0);
            symboles[i].global = 1; symboles[i].sec = courante; symboles[i].valeur = position();
            symboles[i].taille = e.n; symboles[i].type = 1;
            sections[courante].taille += e.n;
            courante = avant;
        } else symboles[i].sec = -2, symboles[i].valeur = e.n;
    } else if (strcmp(d, ".type") && strcmp(d, ".size") && strcmp(d, ".file") && strcmp(d, ".ident") && strcmp(d, ".local")) erreur("directive inconnue", d);
}
static void assemble_ligne(char *l)
{
    /* commentaire : # hors chaine et hors caractere */
    for (char *p = l, dans = 0; *p; p++) {
        if (*p == '\\' && p[1]) p++;
        else if (*p == '"') dans = !dans;
        else if (*p == '\'' && !dans && p[1]) p++;
        else if (*p == '#' && !dans) { *p = 0; break; }
    }
    const char *s = blancs(l);
    char mot[256];
    for (;;) {
        int n = 0;
        while (suite_nom((unsigned char)s[n]) && n < 255) mot[n] = s[n], n++;
        mot[n] = 0;
        if (!n || s[n] != ':') break;
        if (n == 1 && isdigit((unsigned char)mot[0])) {
            int c = mot[0] - '0';
            char t[32];
            nom_local(t, c, ++compte_local[c]);
            definit(t);
        } else definit(mot);
        s = blancs(s + n + 1);
    }
    if (!*s) return;
    int n = 0;
    while (*s && *s != ' ' && *s != '\t' && n < 255) mot[n++] = *s++;
    mot[n] = 0;
    s = blancs(s);
    if (mot[0] == '.') { directive(mot, s); return; }
    if (!strcmp(mot, "lock")) { octet(0xF0); assemble_ligne((char *)s); return; }
    /* prefixe rep */
    if (!strcmp(mot, "rep") || !strcmp(mot, "repe") || !strcmp(mot, "repz") || !strcmp(mot, "repne") || !strcmp(mot, "repnz")) {
        octet(mot[3] == 'n' ? 0xF2 : 0xF3);
        assemble_ligne((char *)s);
        return;
    }
    Operande op[3];
    int nop = 0, profondeur = 0;
    const char *debut = s;
    for (const char *p = s; *s; p++) {
        if (*p == '(') profondeur++;
        if (*p == ')') profondeur--;
        if (*p == '\'' && p[1]) p++;
        if (*p && (*p != ',' || profondeur)) continue;
        char t[256];
        int k = p - debut < 255 ? p - debut : 255;
        memcpy(t, debut, k);
        while (k && (t[k - 1] == ' ' || t[k - 1] == '\t' || t[k - 1] == '\r')) k--;
        t[k] = 0;
        if (nop == 3) erreur("trop d'operandes", NULL);
        operande(t, &op[nop++]);
        if (!*p) break;
        debut = p + 1;
    }
    if (!instruction(mot, op, nop)) erreur("instruction inconnue ou operandes impossibles", mot);
}
static void assemble_fichier(FILE *f)
{
    char *l = NULL;
    size_t cap = 0;
    ligne = 0;
    while (getline(&l, &cap, f) >= 0) {
        ligne++;
        l[strcspn(l, "\n")] = 0;
        assemble_ligne(l);
    }
    free(l);
}
/* les sauts internes a une section se calculent ; le reste devient une relocation */
static void resout(void)
{
    for (int i = 0; i < nrefs; i++) {
        Ref *r = &refs[i];
        Symbole *y = &symboles[r->sym];
        ligne = r->ligne;
        if (strchr(y->nom, '\x02') && y->sec == -1) erreur("etiquette numerique introuvable", NULL);
        if ((r->type == R_PC32 || r->type == R_PLT32) && y->sec == r->sec && !y->global) {
            long v = y->valeur + r->ajout - (long)r->ou;
            memcpy(sections[r->sec].t.p + r->ou, &v, 4);
            continue;
        }
        if (y->sec == -1 && !y->global) y->global = 1;
    }
}
static unsigned chaine(Tampon *t, const char *s) { unsigned o = t->n; octets(t, s, strlen(s) + 1); return o; }
static void ecrit(const char *sortie)
{
    Tampon str = { 0 }, shstr = { 0 }, symt = { 0 }, o = { 0 };
    Shdr sh[2 * NSEC + 4];
    memset(sh, 0, sizeof sh);
    int n = 1;
    for (int i = 0; i < nsections; i++) sections[i].rang = n++;
    for (int i = 0; i < nrefs; i++) {
        Ref *r = &refs[i];
        Symbole *y = &symboles[r->sym];
        if ((r->type == R_PC32 || r->type == R_PLT32) && y->sec == r->sec && !y->global) continue;
        if (!sections[r->sec].rang_rela) sections[r->sec].rang_rela = n++;
    }
    int isym = n++, istr = n++, ishstr = n++;
    chaine(&str, ""); chaine(&shstr, "");
    octets(&symt, NULL, sizeof(Esym));
    int rang = 1, locaux = 1;
    for (int global = 0; global < 2; global++) {
        for (int i = 0; i < nsymboles; i++) {
            Symbole *y = &symboles[i];
            if (y->sec == -1) y->global = y->global ? y->global : 1;
            if (!!y->global != global) continue;
            Esym e = { 0 };
            e.name = chaine(&str, y->nom);
            e.info = (y->global == 2 ? 2 : y->global) << 4 | y->type;
            e.shndx = y->sec == -1 ? 0 : y->sec == -2 ? 0xfff1 : sections[y->sec].rang;
            e.value = y->sec == -1 ? 0 : y->valeur;
            e.size = y->taille;
            octets(&symt, &e, sizeof e);
            y->rang = rang++;
        }
        if (!global) locaux = rang;
    }
    for (int i = 0; i < nrefs; i++) {
        Ref *r = &refs[i];
        Symbole *y = &symboles[r->sym];
        if ((r->type == R_PC32 || r->type == R_PLT32) && y->sec == r->sec && !y->global) continue;
        Rela x = { r->ou, (unsigned long)y->rang << 32 | r->type, r->ajout };
        octets(&sections[r->sec].rela, &x, sizeof x);
    }
    octets(&o, NULL, sizeof(Ehdr));
    #define PLACE(i, nom_, type_, flags_, p, taille_, al) do { while (o.n % 16) octets(&o, NULL, 1); \
        sh[i].name = chaine(&shstr, nom_); sh[i].type = type_; sh[i].flags = flags_; sh[i].offset = o.n; sh[i].size = taille_; sh[i].align = al; \
        if (type_ != 8 && taille_) octets(&o, p, taille_); } while (0)
    for (int i = 0; i < nsections; i++) {
        Section *s = &sections[i];
        PLACE(s->rang, s->nom, s->type, s->flags, s->t.p, s->type == 8 ? s->taille : s->t.n, s->align);
        if (!s->rang_rela) continue;
        char nom[80];
        snprintf(nom, sizeof nom, ".rela%s", s->nom);
        PLACE(s->rang_rela, nom, 4, 0, s->rela.p, s->rela.n, 8);
        sh[s->rang_rela].link = isym; sh[s->rang_rela].info = s->rang; sh[s->rang_rela].entsize = sizeof(Rela);
    }
    PLACE(isym, ".symtab", 2, 0, symt.p, symt.n, 8);
    sh[isym].link = istr; sh[isym].info = locaux; sh[isym].entsize = sizeof(Esym);
    PLACE(istr, ".strtab", 3, 0, str.p, str.n, 1);
    chaine(&shstr, "");                                     /* le nom de .shstrtab doit y etre avant sa copie */
    sh[ishstr].name = chaine(&shstr, ".shstrtab");
    while (o.n % 16) octets(&o, NULL, 1);
    sh[ishstr].type = 3; sh[ishstr].offset = o.n; sh[ishstr].size = shstr.n; sh[ishstr].align = 1;
    octets(&o, shstr.p, shstr.n);
    while (o.n % 16) octets(&o, NULL, 1);
    Ehdr e = { { 0x7f, 'E', 'L', 'F', 2, 1, 1 }, 1, 62, 1, 0, 0, o.n, 0, sizeof e, 0, 0, sizeof(Shdr), n, ishstr };
    octets(&o, sh, n * sizeof *sh);
    memcpy(o.p, &e, sizeof e);
    int f = open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (f < 0 || write(f, o.p, o.n) != (ssize_t)o.n || close(f)) { perror(sortie); exit(1); }
}
int main(int ac, char **av)
{
    const char *sortie = "a.out";
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "-o") && i + 1 < ac) sortie = av[++i];
        else { fprintf(stderr, "usage: as [-o sortie] [fichier ...]\n"); return 2; }
    }
    courante = section(".text", 6, 1);
    if (i == ac) assemble_fichier(stdin);
    for (; i < ac; i++) {
        fichier = av[i];
        FILE *f = strcmp(av[i], "-") ? fopen(av[i], "r") : stdin;
        if (!f) { perror(av[i]); return 1; }
        assemble_fichier(f);
        if (f != stdin) fclose(f);
    }
    resout();
    ecrit(sortie);
    return 0;
}
