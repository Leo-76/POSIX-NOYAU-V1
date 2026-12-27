/* nm : les symboles d'objets, d'executables et d'archives ELF64 */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include <fcntl.h>
#include "../elf64.h"

static int tous_chemins, globaux, indefinis, portable, par_valeur, complet, base = 0, statut;
typedef struct { const char *nom; char type; unsigned long valeur, taille; } Ligne;
static int compare(const void *a, const void *b)
{
    const Ligne *x = a, *y = b;
    if (par_valeur && x->valeur != y->valeur) return x->valeur < y->valeur ? -1 : 1;
    return strcmp(x->nom, y->nom);
}
static char lettre(const Esym *s, const Shdr *sh, int ns)
{
    int lien = s->info >> 4, genre = s->info & 15;
    if (lien == 2) return genre == 1 ? (s->shndx ? 'V' : 'v') : s->shndx ? 'W' : 'w';
    char c;
    if (!s->shndx) return 'U';
    if (s->shndx == 0xfff1) c = 'A';
    else if (s->shndx == 0xfff2) c = 'C';
    else if (s->shndx >= ns) c = '?';
    else if (sh[s->shndx].type == 8) c = 'B';
    else if (sh[s->shndx].flags & 4) c = 'T';
    else if (sh[s->shndx].flags & 1) c = 'D';
    else if (sh[s->shndx].flags & 2) c = 'R';
    else c = 'N';
    return !lien && c != '?' ? tolower((unsigned char)c) : c;
}
static void objet(const unsigned char *d, size_t n, const char *fichier, const char *membre, int plusieurs)
{
    char titre[512];
    if (membre) snprintf(titre, sizeof titre, "%s[%s]", fichier, membre); else snprintf(titre, sizeof titre, "%s", fichier);
    if (!elf_valide(d, n)) { fprintf(stderr, "nm: %s : format non reconnu\n", titre); statut = 1; return; }
    const Ehdr *e = (const void *)d;
    const Shdr *sh = (const void *)(d + e->shoff);
    Ligne *l = NULL;
    int nl = 0, table = 0;
    for (int i = 0; i < e->shnum; i++) {
        if (sh[i].type != 2 || sh[i].link >= e->shnum) continue;
        table = 1;
        const Esym *s = (const void *)(d + sh[i].offset);
        const char *str = (const char *)d + sh[sh[i].link].offset;
        unsigned long ns = sh[i].size / sizeof *s;
        l = ar_memoire(l, ns * sizeof *l);
        for (unsigned long k = 1; k < ns; k++) {
            int genre = s[k].info & 15, lien = s[k].info >> 4;
            const char *nom = s[k].name < sh[sh[i].link].size ? str + s[k].name : "";
            if (genre == 4) continue;                               /* noms de fichiers */
            if (genre == 3) {                                       /* sections : avec -f */
                if (!complet || s[k].shndx >= e->shnum || e->shstrndx >= e->shnum) continue;
                nom = (const char *)d + sh[e->shstrndx].offset + sh[s[k].shndx].name;
            }
            if (!*nom || (globaux && !lien) || (indefinis && s[k].shndx)) continue;
            l[nl++] = (Ligne){ nom, lettre(&s[k], sh, e->shnum), s[k].value, s[k].size };
        }
    }
    if (!table) fprintf(stderr, "nm: %s : aucun symbole\n", titre);
    if (nl) qsort(l, nl, sizeof *l, compare);
    if (!tous_chemins && (plusieurs || membre)) printf(portable ? "%s:\n" : "\n%s:\n", titre);
    int b = base ? base : portable ? 'x' : 'd';
    const char *fmt = b == 'x' ? "%lx" : b == 'o' ? "%lo" : "%lu";
    for (int i = 0; i < nl; i++) {
        char v[32] = "", t[32] = "";
        if (l[i].type != 'U' && l[i].type != 'w' && l[i].type != 'v') { snprintf(v, sizeof v, fmt, l[i].valeur); snprintf(t, sizeof t, fmt, l[i].taille); }
        if (tous_chemins) printf("%s: ", titre);
        if (portable) printf("%s %c %s %s\n", l[i].nom, l[i].type, v, t);
        else printf("%20s %c %s\n", v, l[i].type, l[i].nom);
    }
    free(l);
}
static void usage(void) { fputs("usage: nm [-APvefox] [-g|-u] [-t d|o|x] fichier ...\n", stderr); exit(2); }
int main(int ac, char **av)
{
    int i, c;
    while ((c = getopt(ac, av, "APvguefoxt:")) != -1) switch (c) {
        case 'A': tous_chemins = 1; break;
        case 'P': portable = 1; break;
        case 'v': par_valeur = 1; break;
        case 'g': globaux = 1; break;
        case 'u': indefinis = 1; break;
        case 'e': break;                            /* globaux et statiques : deja le cas */
        case 'f': complet = 1; break;
        case 'o': base = 'o'; break;
        case 'x': base = 'x'; break;
        case 't': if (!strchr("dox", *optarg) || !*optarg || optarg[1]) usage(); base = *optarg; break;
        default: usage();
    }
    i = optind;
    if (i >= ac) usage();
    int plusieurs = ac - i > 1;
    for (; i < ac; i++) {
        size_t n;
        unsigned char *d = lit_tout(av[i], &n);
        if (!d) { fprintf(stderr, "nm: %s : illisible\n", av[i]); statut = 1; continue; }
        Archive a = { 0 };
        int r = ar_decode(d, n, &a);
        if (r < 0) { fprintf(stderr, "nm: %s : archive abimee\n", av[i]); statut = 1; }
        else if (r) for (int k = 0; k < a.n; k++) objet(a.m[k].d, a.m[k].taille, av[i], a.m[k].nom, 1);
        else objet(d, n, av[i], NULL, plusieurs);
    }
    return fflush(stdout) ? 1 : statut;
}
