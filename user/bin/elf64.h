/* formats ELF64 et archive, communs a c17, ar, nm et strip */
typedef struct { unsigned char ident[16]; unsigned short type, machine; unsigned version; unsigned long entry, phoff, shoff; unsigned flags;
    unsigned short ehsize, phentsize, phnum, shentsize, shnum, shstrndx; } Ehdr;
typedef struct { unsigned name, type; unsigned long flags, addr, offset, size; unsigned link, info; unsigned long align, entsize; } Shdr;
typedef struct { unsigned name; unsigned char info, other; unsigned short shndx; unsigned long value, size; } Esym;
typedef struct { unsigned long offset, info; long addend; } Rela;
typedef struct { unsigned type, flags; unsigned long offset, vaddr, paddr, filesz, memsz, align; } Phdr;

/* objet ELF64 dont les tables tiennent dans les n octets lus */
static int elf_valide(const unsigned char *d, size_t n)
{
    const Ehdr *e = (const void *)d;
    if (n < sizeof *e || memcmp(d, "\177ELF\2\1", 6)) return 0;
    if (!e->shnum) return 1;
    if (e->shoff > n || (n - e->shoff) / sizeof(Shdr) < e->shnum) return 0;
    const Shdr *s = (const void *)(d + e->shoff);
    for (int i = 0; i < e->shnum; i++) if (s[i].type != 8 && (s[i].offset > n || s[i].size > n - s[i].offset)) return 0;
    return 1;
}

typedef struct { char *nom; long date; unsigned uid, gid, mode; size_t taille; unsigned char *d; } Membre_ar;
typedef struct { Membre_ar *m; int n, cap; } Archive;

static void *ar_memoire(void *p, size_t n)
{
    if (!(p = realloc(p, n ? n : 1))) { fputs("memoire insuffisante\n", stderr); exit(1); }
    return p;
}
static Membre_ar *ar_insere(Archive *a, int i)
{
    if (a->n == a->cap) a->m = ar_memoire(a->m, (a->cap = a->cap * 2 + 16) * sizeof *a->m);
    memmove(a->m + i + 1, a->m + i, (a->n++ - i) * sizeof *a->m);
    memset(a->m + i, 0, sizeof *a->m);
    return a->m + i;
}
static long ar_nombre(const unsigned char *p, int n, int base)
{
    char t[24];
    memcpy(t, p, n); t[n] = 0;
    return strtol(t, NULL, base);
}
/* 0 si ce n'est pas une archive, -1 si elle est abimee ; la table des symboles est sautee */
static int ar_decode(const unsigned char *d, size_t n, Archive *a)
{
    if (n < 8 || memcmp(d, "!<arch>\n", 8)) return 0;
    const unsigned char *longs = NULL;
    size_t nl = 0;
    for (size_t p = 8; p < n; ) {
        if (p + 60 > n || d[p + 58] != '`' || d[p + 59] != '\n') return -1;
        long taille = ar_nombre(d + p + 48, 10, 10);
        if (taille < 0 || (size_t)taille > n - p - 60) return -1;
        const unsigned char *h = d + p, *contenu = h + 60;
        p += 60 + taille + (taille & 1);
        if (!memcmp(h, "/ ", 2)) continue;
        if (!memcmp(h, "//", 2)) { longs = contenu; nl = taille; continue; }
        const unsigned char *nom = h;
        size_t l = 0;
        if (h[0] == '/') {
            long o = ar_nombre(h + 1, 15, 10);
            if (!longs || o < 0 || (size_t)o >= nl) return -1;
            nom = longs + o;
            while (o + l < nl && nom[l] != '/' && nom[l] != '\n') l++;
        } else while (l < 16 && nom[l] != '/') l++;
        if (h[0] != '/' && l == 16) while (l && nom[l - 1] == ' ') l--;
        Membre_ar *m = ar_insere(a, a->n);
        m->nom = ar_memoire(NULL, l + 1); memcpy(m->nom, nom, l); m->nom[l] = 0;
        m->date = ar_nombre(h + 16, 12, 10); m->uid = ar_nombre(h + 28, 6, 10); m->gid = ar_nombre(h + 34, 6, 10);
        m->mode = ar_nombre(h + 40, 8, 8); m->taille = taille;
        m->d = ar_memoire(NULL, taille);             /* copie alignee */
        memcpy(m->d, contenu, taille);
    }
    return 1;
}
typedef struct { unsigned char *p; size_t n, cap; } Sortie;
static void sortie(Sortie *s, const void *p, size_t n)
{
    if (s->n + n > s->cap) s->p = ar_memoire(s->p, s->cap = (s->n + n) * 2 + 256);
    if (n) memcpy(s->p + s->n, p, n);
    s->n += n;
}
static void ar_entete(Sortie *s, const char *nom, long date, unsigned uid, unsigned gid, unsigned mode, size_t taille)
{
    char h[128];
    snprintf(h, sizeof h, "%-16s%-12ld%-6u%-6u%-8o%-10lu`\n", nom, date, uid % 1000000, gid % 1000000, mode, (unsigned long)taille);
    sortie(s, h, 60);
}
/* les symboles definis et visibles d'un objet relogeable */
static void ar_symboles(const unsigned char *d, size_t n, Sortie *noms, unsigned *nb, unsigned long **ou, unsigned *cap, unsigned long membre)
{
    if (!elf_valide(d, n) || ((const Ehdr *)d)->type != 1) return;
    const Ehdr *e = (const void *)d;
    const Shdr *sh = (const void *)(d + e->shoff);
    for (int i = 0; i < e->shnum; i++) {
        if (sh[i].type != 2 || sh[i].link >= e->shnum) continue;
        const Esym *s = (const void *)(d + sh[i].offset);
        const char *str = (const char *)d + sh[sh[i].link].offset;
        for (unsigned long k = 1; k < sh[i].size / sizeof *s; k++) {
            if (!(s[k].info >> 4) || !s[k].shndx || s[k].name >= sh[sh[i].link].size) continue;
            sortie(noms, str + s[k].name, strlen(str + s[k].name) + 1);
            if (*nb == *cap) *ou = ar_memoire(*ou, (*cap = *cap * 2 + 64) * sizeof **ou);
            (*ou)[(*nb)++] = membre;
        }
    }
}
static void gros_boutiste(Sortie *s, unsigned v) { unsigned char o[4] = { v >> 24, v >> 16, v >> 8, v }; sortie(s, o, 4); }
/* format de GNU : table des symboles "/", noms longs "//" */
static inline void ar_code(const Archive *a, Sortie *s)
{
    Sortie noms = { 0 }, longs = { 0 };
    unsigned nb = 0, cap = 0;
    unsigned long *ou = NULL, *place = ar_memoire(NULL, a->n * sizeof *place);
    char (*titre)[24] = ar_memoire(NULL, a->n * sizeof *titre);
    int objets = 0;
    for (int i = 0; i < a->n; i++) {
        Membre_ar *m = &a->m[i];
        if (strlen(m->nom) < 16) snprintf(titre[i], 24, "%s/", m->nom);
        else {
            snprintf(titre[i], 24, "/%lu", (unsigned long)longs.n);
            sortie(&longs, m->nom, strlen(m->nom)); sortie(&longs, "/\n", 2);
        }
        if (elf_valide(m->d, m->taille) && ((Ehdr *)m->d)->type == 1) objets = 1;
        ar_symboles(m->d, m->taille, &noms, &nb, &ou, &cap, i);
    }
    size_t table = objets ? 4 + 4 * (size_t)nb + noms.n : 0;
    size_t p = 8 + (objets ? 60 + table + (table & 1) : 0) + (longs.n ? 60 + longs.n + (longs.n & 1) : 0);
    for (int i = 0; i < a->n; i++) { place[i] = p; p += 60 + a->m[i].taille + (a->m[i].taille & 1); }
    sortie(s, "!<arch>\n", 8);
    if (objets) {
        ar_entete(s, "/", 0, 0, 0, 0, table);
        gros_boutiste(s, nb);
        for (unsigned i = 0; i < nb; i++) gros_boutiste(s, place[ou[i]]);
        sortie(s, noms.p, noms.n);
        if (table & 1) sortie(s, "\n", 1);
    }
    if (longs.n) {
        ar_entete(s, "//", 0, 0, 0, 0, longs.n);
        sortie(s, longs.p, longs.n);
        if (longs.n & 1) sortie(s, "\n", 1);
    }
    for (int i = 0; i < a->n; i++) {
        Membre_ar *m = &a->m[i];
        ar_entete(s, titre[i], m->date, m->uid, m->gid, m->mode, m->taille);
        sortie(s, m->d, m->taille);
        if (m->taille & 1) sortie(s, "\n", 1);
    }
    free(noms.p); free(longs.p); free(ou); free(place); free(titre);
}
static inline unsigned char *lit_tout(const char *nom, size_t *n)
{
    int f = open(nom, O_RDONLY);
    if (f < 0) return NULL;
    size_t cap = 65536, l = 0;
    unsigned char *b = ar_memoire(NULL, cap);
    ssize_t k;
    while ((k = read(f, b + l, cap - l)) > 0) if ((l += k) == cap) b = ar_memoire(b, cap *= 2);
    close(f);
    if (k < 0) { free(b); return NULL; }
    *n = l;
    return b;
}
static inline int ecrit_tout(const char *nom, const void *p, size_t n, int mode)
{
    int f = open(nom, O_WRONLY | O_CREAT | O_TRUNC, mode);
    if (f < 0) return -1;
    const char *c = p;
    while (n) {
        ssize_t k = write(f, c, n);
        if (k <= 0) { close(f); return -1; }
        c += k; n -= k;
    }
    return close(f);
}
