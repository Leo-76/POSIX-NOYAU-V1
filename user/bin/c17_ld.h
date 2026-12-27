/* c17 : ecriture des objets ELF et edition des liens */
typedef struct { unsigned char ident[16]; unsigned short type, machine; unsigned version; unsigned long entry, phoff, shoff; unsigned flags;
    unsigned short ehsize, phentsize, phnum, shentsize, shnum, shstrndx; } Ehdr;
typedef struct { unsigned name, type; unsigned long flags, addr, offset, size; unsigned link, info; unsigned long align, entsize; } Shdr;
typedef struct { unsigned name; unsigned char info, other; unsigned short shndx; unsigned long value, size; } Esym;
typedef struct { unsigned long offset, info; long addend; } Rela;
typedef struct { unsigned type, flags; unsigned long offset, vaddr, paddr, filesz, memsz, align; } Phdr;

static unsigned ajoute_chaine(Tampon *t, const char *s) { unsigned o = t->n; octets(t, s, strlen(s) + 1); return o; }

/* l'objet en construction, au format ELF relogeable */
static void ecrit_objet(Tampon *o)
{
    enum { S_NUL, S_TEXT, S_RO, S_DATA, S_BSS, S_RTEXT, S_RDATA, S_SYM, S_STR, S_SHSTR, S_N };
    static const char *noms[S_N] = { "", ".text", ".rodata", ".data", ".bss", ".rela.text", ".rela.data", ".symtab", ".strtab", ".shstrtab" };
    Tampon str = { 0 }, shstr = { 0 }, sym = { 0 }, rt = { 0 }, rd = { 0 };
    Shdr sh[S_N] = { { 0 } };
    int *rang = zalloc((nsyms + 1) * sizeof *rang), n = 1, locaux = 1;
    ajoute_chaine(&str, "");
    octets(&sym, NULL, sizeof(Esym));
    for (int global = 0; global < 2; global++) {
        for (int i = 0; i < nsyms; i++) {
            if (!!syms[i].global != global) continue;
            Esym e = { 0 };
            e.name = ajoute_chaine(&str, syms[i].nom);
            e.info = global << 4 | (syms[i].sec == SEC_CODE ? 2 : syms[i].sec == SEC_AUCUNE ? 0 : 1);
            e.shndx = syms[i].sec;                      /* SEC_x et S_x coincident */
            e.value = syms[i].valeur; e.size = syms[i].taille;
            octets(&sym, &e, sizeof e);
            rang[i] = n++;
        }
        if (!global) locaux = n;
    }
    for (int s = SEC_CODE; s <= SEC_DON; s += SEC_DON - SEC_CODE)
        for (int i = 0; i < nrelocs[s]; i++) {
            Reloc *r = &relocs[s][i];
            Rela x = { r->ou, (unsigned long)rang[r->sym] << 32 | r->type, r->ajout };
            octets(s == SEC_CODE ? &rt : &rd, &x, sizeof x);
        }
    Tampon *contenu[S_N] = { NULL, &sec[SEC_CODE], &sec[SEC_RO], &sec[SEC_DON], NULL, &rt, &rd, &sym, &str, &shstr };
    for (int i = 0; i < S_N; i++) sh[i].name = ajoute_chaine(&shstr, noms[i]);
    octets(o, NULL, sizeof(Ehdr));
    for (int i = 1; i < S_N; i++) {
        aligne(o, 16);
        sh[i].type = i == S_BSS ? 8 : i == S_SYM ? 2 : i == S_STR || i == S_SHSTR ? 3 : i == S_RTEXT || i == S_RDATA ? 4 : 1;
        sh[i].flags = i == S_TEXT ? 6 : i == S_RO ? 2 : i == S_DATA || i == S_BSS ? 3 : 0;
        sh[i].offset = o->n;
        sh[i].size = i == S_BSS ? (unsigned long)taille_bss : contenu[i]->n;
        sh[i].align = i <= S_BSS ? 16 : 8;
        if (contenu[i]) octets(o, contenu[i]->p, contenu[i]->n);
    }
    sh[S_RTEXT].link = sh[S_RDATA].link = S_SYM; sh[S_RTEXT].info = S_TEXT; sh[S_RDATA].info = S_DATA;
    sh[S_RTEXT].entsize = sh[S_RDATA].entsize = sizeof(Rela);
    sh[S_SYM].link = S_STR; sh[S_SYM].info = locaux; sh[S_SYM].entsize = sizeof(Esym);
    aligne(o, 16);
    Ehdr e = { { 0x7f, 'E', 'L', 'F', 2, 1, 1 }, 1, 62, 1, 0, 0, o->n, 0, sizeof e, 0, 0, sizeof(Shdr), S_N, S_SHSTR };
    octets(o, sh, sizeof sh);
    memcpy(o->p, &e, sizeof e);
}

/* ---------- edition des liens ---------- */
typedef struct objet Objet;
typedef struct { Shdr h; unsigned char *p; unsigned long adresse; int vivante; Rela *rel; long nrel; } Section;
struct objet { const char *nom; int bibliotheque, ns; Section *s; Esym *sym; long nsym; const char *str; };
typedef struct global { const char *nom; Objet *o; Esym *e; struct global *s; } Global;
#define NGLOB 4096
static Global *globaux[NGLOB];
static Global *cherche_global(const char *n, int cree)
{
    unsigned h = hache(n) % NGLOB;
    for (Global *g = globaux[h]; g; g = g->s) if (!strcmp(g->nom, n)) return g;
    if (!cree) return NULL;
    Global *g = zalloc(sizeof *g);
    g->nom = n; g->s = globaux[h];
    return globaux[h] = g;
}
static Objet *lit_objet(const char *nom, unsigned char *d, size_t n, int bibliotheque)
{
    Ehdr *e = (void *)d;
    if (n < sizeof *e || memcmp(d, "\177ELF\2\1", 6) || e->type != 1 || e->machine != 62) erreur_en(nom, 0, "ce n'est pas un objet x86_64 relogeable");
    Objet *o = zalloc(sizeof *o);
    o->nom = nom; o->bibliotheque = bibliotheque; o->ns = e->shnum;
    o->s = zalloc(o->ns * sizeof *o->s);
    for (int i = 0; i < o->ns; i++) {
        o->s[i].h = *(Shdr *)(d + e->shoff + i * sizeof(Shdr));
        if (o->s[i].h.type != 8) o->s[i].p = d + o->s[i].h.offset;
    }
    for (int i = 0; i < o->ns; i++) {
        Section *s = &o->s[i];
        if (s->h.type == 4) { o->s[s->h.info].rel = (void *)s->p; o->s[s->h.info].nrel = s->h.size / sizeof(Rela); }
        if (s->h.type == 2) { o->sym = (void *)s->p; o->nsym = s->h.size / sizeof(Esym); o->str = (char *)o->s[s->h.link].p; }
    }
    for (long i = 1; i < o->nsym; i++) {
        Esym *x = &o->sym[i];
        if (!(x->info >> 4) || !x->shndx) continue;
        if (x->shndx == 0xfff2) erreur_en(nom, 0, "symbole commun non gere : compiler avec -fno-common");
        Global *g = cherche_global(o->str + x->name, 1);
        int faible = x->info >> 4 == 2, ancien_faible = g->e && g->e->info >> 4 == 2;
        /* un fichier de l'utilisateur l'emporte sur la bibliotheque, une definition forte sur une faible */
        if (!g->e || (g->o->bibliotheque && !bibliotheque) || (ancien_faible && !faible && g->o->bibliotheque == bibliotheque)) g->o = o, g->e = x;
        else if (!bibliotheque && !g->o->bibliotheque && !faible && !ancien_faible) erreur_en(nom, 0, "definition multiple de %s", o->str + x->name);
    }
    return o;
}
/* la section et le deplacement que designe un symbole ; 0 s'il n'est defini nulle part */
static Section *resout(Objet *o, long i, unsigned long *val, int *absent)
{
    Esym *x = &o->sym[i];
    *absent = 0;
    if (x->info >> 4) {
        Global *g = cherche_global(o->str + x->name, 0);
        if (!g || !g->e) { *absent = x->info >> 4 != 2; return NULL; }
        o = g->o; x = g->e;
    }
    *val = x->value;
    if (x->shndx == 0xfff1) return NULL;
    return x->shndx ? &o->s[x->shndx] : NULL;
}
static void lie(Objet **objets, int n, const char *sortie)
{
    Global *g = cherche_global("_start", 0);
    if (!g || !g->e) erreur_en(NULL, 0, "bibliotheque sans _start");
    /* ne garder que les sections atteintes depuis le point d'entree */
    int cap = 0;
    for (int i = 0; i < n; i++) cap += objets[i]->ns;
    struct { Objet *o; Section *s; } *file = zalloc(cap * sizeof *file);
    int tete = 0, queue = 0, manque = 0;
    g->o->s[g->e->shndx].vivante = 1;
    file[queue].o = g->o; file[queue++].s = &g->o->s[g->e->shndx];
    while (tete < queue) {
        Objet *o = file[tete].o;
        Section *s = file[tete++].s;
        for (long k = 0; k < s->nrel; k++) {
            long i = s->rel[k].info >> 32;
            unsigned long v;
            int absent;
            Section *c = resout(o, i, &v, &absent);
            if (absent) { fprintf(stderr, "c17: %s : reference indefinie vers %s\n", o->nom, o->str + o->sym[i].name); manque = 1; }
            if (!c || c->vivante) continue;
            c->vivante = 1;
            Objet *p = NULL;
            for (int q = 0; q < n && !p; q++) if (c >= objets[q]->s && c < objets[q]->s + objets[q]->ns) p = objets[q];
            file[queue].o = p; file[queue++].s = c;
        }
    }
    if (manque) exit(1);
    /* placement : code et constantes, puis donnees, puis zone nulle */
    unsigned long base = 0x40000000UL, a = base;
    Tampon texte = { 0 }, donnees = { 0 };
    unsigned long debut_don = 0, fin_fichier = 0;
    for (int passe = 0; passe < 4; passe++) {
        if (passe == 2) { a = (a + 4095) & ~4095UL; debut_don = a; }
        for (int i = 0; i < n; i++) for (int k = 0; k < objets[i]->ns; k++) {
            Section *s = &objets[i]->s[k];
            if (!s->vivante || !(s->h.flags & 2)) continue;
            int genre = s->h.type == 8 ? 3 : s->h.flags & 1 ? 2 : s->h.flags & 4 ? 0 : 1;
            if (genre != passe) continue;
            unsigned long al = s->h.align ? s->h.align : 1;
            a = (a + al - 1) & ~(al - 1);
            s->adresse = a; a += s->h.size;
        }
        if (passe == 2) fin_fichier = a;
        if (passe == 1) texte.n = a - base;
    }
    size_t lt = texte.n;
    texte.n = 0;
    octets(&texte, NULL, lt);
    octets(&donnees, NULL, fin_fichier - debut_don);
    for (int i = 0; i < n; i++) for (int k = 0; k < objets[i]->ns; k++) {
        Section *s = &objets[i]->s[k];
        if (!s->vivante || !(s->h.flags & 2) || s->h.type == 8) continue;
        unsigned char *d = s->adresse >= debut_don ? donnees.p + (s->adresse - debut_don) : texte.p + (s->adresse - base);
        memcpy(d, s->p, s->h.size);
        for (long r = 0; r < s->nrel; r++) {
            Rela *x = &s->rel[r];
            unsigned long v = 0, cible = 0;
            int absent, type = x->info & 0xffffffff;
            Section *c = resout(objets[i], x->info >> 32, &v, &absent);
            if (c) cible = c->adresse + v; else cible = v;
            cible += x->addend;
            unsigned long p = s->adresse + x->offset;
            if (type == R_64) memcpy(d + x->offset, &cible, 8);
            else if (type == R_32 || type == R_32S) { unsigned u = cible; memcpy(d + x->offset, &u, 4); }
            else if (type == R_PC32 || type == R_PLT32) { unsigned u = cible - p; memcpy(d + x->offset, &u, 4); }
            else erreur_en(objets[i]->nom, 0, "relocation non geree : %d", type);
        }
    }
    unsigned long entree = g->o->s[g->e->shndx].adresse + g->e->value;
    Ehdr e = { { 0x7f, 'E', 'L', 'F', 2, 1, 1 }, 2, 62, 1, entree, sizeof e, 0, 0, sizeof e, sizeof(Phdr), 2, 0, 0, 0 };
    unsigned long place_don = 4096 + ((texte.n + 4095) & ~4095UL);
    Phdr ph[2] = { { 1, 5, 4096, base, base, texte.n, texte.n, 4096 }, { 1, 6, place_don, debut_don, debut_don, donnees.n, a - debut_don, 4096 } };
    Tampon o = { 0 };
    octets(&o, &e, sizeof e); octets(&o, ph, sizeof ph);
    octets(&o, NULL, 4096 - o.n);
    octets(&o, texte.p, texte.n);
    octets(&o, NULL, place_don - o.n);
    octets(&o, donnees.p, donnees.n);
    unlink(sortie);
    int f = open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (f < 0 || write(f, o.p, o.n) != (long)o.n || close(f)) { perror(sortie); exit(1); }
}
