/* ld [-o sortie] [-e entree] [-L dossier] [-l nom] objet.o archive.a ...
   Lie des objets ELF64 relogeables et des archives en un executable statique. */
#include <libc.h>
#include "../elf64.h"

#define BASE 0x40000000UL
#define SH_ECRIT 1
#define SH_ALLOUE 2
#define SH_CODE 4
#define SHT_NOBITS 8

typedef struct { const char *nom; unsigned char *d; Ehdr *e; Shdr *s; Esym *sym; long nsym; const char *str; unsigned long *adresse; } Objet;
typedef struct { const char *nom; Objet *o; Esym *e; unsigned long commun, alignement, adresse; int fort; } Global;

static Objet **objets;
static int nobjets, capobjets;
static Global *globaux;
static int nglobaux, capglobaux;

static void echec(const char *a, const char *b) { fprintf(stderr, "ld: %s%s%s\n", a, b ? " : " : "", b ? b : ""); exit(1); }
static void *zone(void *p, size_t n)
{
    if (!(p = realloc(p, n ? n : 1))) echec("memoire insuffisante", NULL);
    return p;
}
static Global *cherche(const char *nom, int cree)
{
    for (int i = 0; i < nglobaux; i++) if (!strcmp(globaux[i].nom, nom)) return &globaux[i];
    if (!cree) return NULL;
    if (nglobaux == capglobaux) globaux = zone(globaux, (capglobaux = capglobaux * 2 + 256) * sizeof *globaux);
    Global *g = &globaux[nglobaux++];
    memset(g, 0, sizeof *g);
    g->nom = nom;
    return g;
}
static void ajoute_objet(const char *nom, unsigned char *d, size_t n)
{
    if (!elf_valide(d, n) || ((Ehdr *)d)->type != 1 || ((Ehdr *)d)->machine != 62) echec(nom, "pas un objet x86_64 relogeable");
    Objet *o = zone(NULL, sizeof *o);
    memset(o, 0, sizeof *o);
    o->nom = nom; o->d = d; o->e = (Ehdr *)d; o->s = (Shdr *)(d + o->e->shoff);
    o->adresse = zone(NULL, o->e->shnum * sizeof *o->adresse);
    memset(o->adresse, 0, o->e->shnum * sizeof *o->adresse);
    for (int i = 0; i < o->e->shnum; i++)
        if (o->s[i].type == 2) {
            o->sym = (Esym *)(d + o->s[i].offset);
            o->nsym = o->s[i].size / sizeof(Esym);
            o->str = (const char *)d + o->s[o->s[i].link].offset;
        }
    if (nobjets == capobjets) objets = zone(objets, (capobjets = capobjets * 2 + 32) * sizeof *objets);
    objets[nobjets++] = o;
    for (long i = 1; i < o->nsym; i++) {
        Esym *x = &o->sym[i];
        int lien = x->info >> 4;
        if (!lien) continue;
        Global *g = cherche(o->str + x->name, 1);
        if (x->shndx == 0) continue;
        if (x->shndx == 0xfff2) {                         /* COMMON : valeur = alignement */
            if (!g->e) { if (x->size > g->commun) g->commun = x->size; if (x->value > g->alignement) g->alignement = x->value; }
            continue;
        }
        if (g->e && g->fort && lien == 1) echec("symbole defini deux fois", g->nom);
        if (!g->e || (lien == 1 && !g->fort)) g->o = o, g->e = x, g->fort = lien == 1, g->commun = 0;
    }
}
/* un membre sert s'il definit un symbole attendu */
static int utile(const unsigned char *d, size_t n)
{
    if (!elf_valide(d, n)) return 0;
    const Ehdr *e = (const void *)d;
    const Shdr *s = (const void *)(d + e->shoff);
    for (int i = 0; i < e->shnum; i++) {
        if (s[i].type != 2) continue;
        const Esym *x = (const void *)(d + s[i].offset);
        const char *str = (const char *)d + s[s[i].link].offset;
        for (size_t k = 1; k < s[i].size / sizeof *x; k++) {
            if (x[k].info >> 4 != 1 || !x[k].shndx || x[k].shndx == 0xfff2) continue;
            Global *g = cherche(str + x[k].name, 0);
            if (g && !g->e && !g->commun) return 1;
        }
    }
    return 0;
}
static void charge(const char *chemin)
{
    int f = open(chemin, O_RDONLY);
    struct stat st;
    if (f < 0 || fstat(f, &st)) echec(chemin, strerror(errno));
    size_t n = st.st_size, lu = 0;
    unsigned char *d = zone(NULL, n);
    while (lu < n) {
        ssize_t k = read(f, d + lu, n - lu);
        if (k <= 0) echec(chemin, "lecture impossible");
        lu += k;
    }
    close(f);
    Archive a = { 0 };
    int r = ar_decode(d, n, &a);
    if (r < 0) echec(chemin, "archive abimee");
    if (!r) { ajoute_objet(chemin, d, n); return; }
    for (int encore = 1; encore; ) {                      /* un membre peut en reclamer un autre */
        encore = 0;
        for (int i = 0; i < a.n; i++)
            if (a.m[i].d && utile(a.m[i].d, a.m[i].taille)) {
                unsigned char *c = zone(NULL, a.m[i].taille);       /* recopie alignee */
                memcpy(c, a.m[i].d, a.m[i].taille);
                ajoute_objet(a.m[i].nom, c, a.m[i].taille);
                a.m[i].d = NULL;
                encore = 1;
            }
    }
}
static unsigned long aligne(unsigned long a, unsigned long al) { return al > 1 ? (a + al - 1) / al * al : a; }
/* la valeur finale du symbole i d'un objet */
static unsigned long valeur(Objet *o, unsigned long i)
{
    if (i >= (unsigned long)o->nsym) echec(o->nom, "symbole hors table");
    Esym *x = &o->sym[i];
    if (x->info >> 4) {
        Global *g = cherche(o->str + x->name, 0);
        if (g->commun) return g->adresse;
        if (!g->e) {
            if (x->info >> 4 == 2) return 0;              /* faible et absent */
            echec("reference indefinie", g->nom);
        }
        o = g->o; x = g->e;
    }
    if (x->shndx == 0xfff1) return x->value;
    return x->shndx < o->e->shnum ? o->adresse[x->shndx] + x->value : 0;
}
int main(int ac, char **av)
{
    const char *sortie = "a.out", *entree = "_start", *dossiers[16] = { "/usr/lib" };
    int ndossiers = 1;
    cherche("_start", 1);
    for (int i = 1; i < ac; i++) {
        char *a = av[i];
        if (a[0] == '-' && strchr("oeLl", a[1]) && a[1]) {
            char *v = a[2] ? a + 2 : i + 1 < ac ? av[++i] : NULL;
            if (!v) echec("argument manquant apres", a);
            if (a[1] == 'o') sortie = v;
            else if (a[1] == 'e') entree = v, cherche(v, 1);
            else if (a[1] == 'L') { if (ndossiers < 16) dossiers[ndossiers++] = v; }
            else {
                char c[PATH_MAX];
                int d = ndossiers;
                while (d-- > 0) {
                    snprintf(c, sizeof c, "%s/lib%s.a", dossiers[d], v);
                    if (!access(c, R_OK)) break;
                }
                if (d < 0) echec("bibliotheque introuvable", v);
                charge(strdup(c));
            }
        } else if (a[0] == '-') {
            fprintf(stderr, "usage: ld [-o sortie] [-e entree] [-L dossier] [-l nom] fichier ...\n");
            return 2;
        } else charge(a);
    }
    if (!nobjets) echec("aucun fichier a lier", NULL);

    /* placement : code, constantes, puis sur une nouvelle page donnees et zone nulle */
    unsigned long a = BASE + 4096, debut_don = 0, fin_fichier = 0, fin_code = 0;
    for (int genre = 0; genre < 4; genre++) {
        if (genre == 2) { fin_code = a; a = aligne(a, 4096); debut_don = a; }
        for (int i = 0; i < nobjets; i++) {
            Objet *o = objets[i];
            for (int k = 1; k < o->e->shnum; k++) {
                Shdr *s = &o->s[k];
                if (!(s->flags & SH_ALLOUE)) continue;
                int g = s->type == SHT_NOBITS ? 3 : s->flags & SH_ECRIT ? 2 : s->flags & SH_CODE ? 0 : 1;
                if (g != genre) continue;
                a = aligne(a, s->align);
                o->adresse[k] = a;
                a += s->size;
            }
        }
        if (genre == 2) fin_fichier = a;
    }
    for (int i = 0; i < nglobaux; i++)
        if (globaux[i].commun) { a = aligne(a, globaux[i].alignement); globaux[i].adresse = a; a += globaux[i].commun; }

    Global *g = cherche(entree, 0);
    if (!g || !g->e) echec("point d'entree absent", entree);
    unsigned long depart = g->o->adresse[g->e->shndx] + g->e->value;

    /* le premier segment commence a BASE : en-tetes puis code */
    size_t code = fin_code - BASE, place_don = aligne(code, 4096), taille = place_don + (fin_fichier - debut_don);
    unsigned char *img = zone(NULL, taille);
    memset(img, 0, taille);
    for (int i = 0; i < nobjets; i++) {
        Objet *o = objets[i];
        for (int k = 1; k < o->e->shnum; k++) {
            Shdr *s = &o->s[k];
            if (!(s->flags & SH_ALLOUE) || s->type == SHT_NOBITS) continue;
            unsigned long ad = o->adresse[k];
            size_t ou = ad >= debut_don ? place_don + (ad - debut_don) : ad - BASE;
            memcpy(img + ou, o->d + s->offset, s->size);
        }
        for (int k = 1; k < o->e->shnum; k++) {
            Shdr *r = &o->s[k];
            if (r->type != 4 || r->info >= o->e->shnum || !(o->s[r->info].flags & SH_ALLOUE)) continue;
            unsigned long ad = o->adresse[r->info];
            size_t ou = ad >= debut_don ? place_don + (ad - debut_don) : ad - BASE;
            const Rela *x = (const void *)(o->d + r->offset);
            for (size_t j = 0; j < r->size / sizeof *x; j++) {
                unsigned type = x[j].info & 0xffffffff;
                if (x[j].offset >= o->s[r->info].size) echec(o->nom, "relocation hors section");
                unsigned long v = valeur(o, x[j].info >> 32) + x[j].addend, p = ad + x[j].offset;
                unsigned char *d = img + ou + x[j].offset;
                unsigned court;
                if (type == 1) memcpy(d, &v, 8);
                else {
                    if (type == 2 || type == 4) v -= p;
                    else if (type != 10 && type != 11) echec(o->nom, "relocation non geree");
                    if (type == 10 ? v > 0xffffffffUL : (long)v != (int)v) echec(o->nom, "relocation trop grande");
                    court = v;
                    memcpy(d, &court, 4);
                }
            }
        }
    }
    /* les symboles, apres les segments : pour nm, adb et prof */
    Esym *syms = NULL;
    char *noms = NULL;
    size_t nsyms = 1, capsyms = 0, lnoms = 1, capnoms = 0;
    for (int i = 0; i < nobjets; i++) {
        Objet *o = objets[i];
        for (long k = 1; k < o->nsym; k++) {
            Esym *x = &o->sym[k];
            const char *nom = o->str + x->name;
            if (!x->shndx || x->shndx >= o->e->shnum || !*nom || (x->info & 15) > 2 || !o->adresse[x->shndx]) continue;
            if (x->info >> 4) { Global *h = cherche(nom, 0); if (!h || h->e != x) continue; }
            else if (*nom == '.') continue;
            if (nsyms >= capsyms) syms = zone(syms, (capsyms = capsyms * 2 + 256) * sizeof *syms);
            size_t l = strlen(nom) + 1;
            if (lnoms + l > capnoms) noms = zone(noms, capnoms = (capnoms + l) * 2 + 1024);
            memcpy(noms + lnoms, nom, l);
            int code = (o->s[x->shndx].flags & SH_CODE) != 0;
            Esym y = { (unsigned)lnoms, (unsigned char)(1 << 4 | (code ? 2 : 1)), 0, (unsigned short)(code ? 1 : 2), o->adresse[x->shndx] + x->value, x->size };
            syms[nsyms++] = y;
            lnoms += l;
        }
    }
    if (!syms) syms = zone(NULL, sizeof *syms);
    if (!noms) noms = zone(NULL, 1);
    memset(&syms[0], 0, sizeof *syms);
    noms[0] = 0;
    static const char chaines[] = "\0.text\0.data\0.symtab\0.strtab\0.shstrtab";
    size_t osym = aligne(taille, 8), onom = osym + nsyms * sizeof *syms, och = onom + lnoms, oent = aligne(och + sizeof chaines, 8);
    Shdr sh[6] = { { 0 },
        { 1, 1, SH_ALLOUE | SH_CODE, BASE + 4096, 4096, code - 4096, 0, 0, 16, 0 },
        { 7, 1, SH_ALLOUE | SH_ECRIT, debut_don, place_don, fin_fichier - debut_don, 0, 0, 16, 0 },
        { 13, 2, 0, 0, osym, nsyms * sizeof *syms, 4, 1, 8, sizeof *syms },
        { 21, 3, 0, 0, onom, lnoms, 0, 0, 1, 0 },
        { 29, 3, 0, 0, och, sizeof chaines, 0, 0, 1, 0 } };
    Ehdr e = { { 0x7f, 'E', 'L', 'F', 2, 1, 1 }, 2, 62, 1, depart, sizeof e, oent, 0, sizeof e, sizeof(Phdr), 2, sizeof(Shdr), 6, 5 };
    Phdr ph[2] = { { 1, 5, 0, BASE, BASE, code, code, 4096 },
                   { 1, 6, place_don, debut_don, debut_don, fin_fichier - debut_don, a - debut_don, 4096 } };
    memcpy(img, &e, sizeof e);
    memcpy(img + sizeof e, ph, sizeof ph);
    unlink(sortie);
    int f = open(sortie, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    img = zone(img, oent + sizeof sh);
    memset(img + taille, 0, oent + sizeof sh - taille);
    memcpy(img + osym, syms, nsyms * sizeof *syms);
    memcpy(img + onom, noms, lnoms);
    memcpy(img + och, chaines, sizeof chaines);
    memcpy(img + oent, sh, sizeof sh);
    taille = oent + sizeof sh;
    if (f < 0 || write(f, img, taille) != (ssize_t)taille || close(f)) echec(sortie, strerror(errno));
    return 0;
}
