/* cxref : references croisees d'un programme C */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include "../lecture_c.h"

typedef struct { char *nom, *fichier, *fonction; int ligne, def; } Ref;
static Ref *r;
static int nr, capr, muet, large = 80;
static const char *courant;
static FILE *o;
static void voit(int genre, const char *nom, int ligne, int def, const char *fonction, const char *type)
{
    (void)type;
    if (nr == capr) r = mem(r, (capr = capr * 2 + 256) * sizeof *r);
    r[nr++] = (Ref){ copie(nom, strlen(nom)), (char *)courant, copie(fonction, strlen(fonction)), ligne, genre == 'f' || genre == 'm' || def };
}
static int compare(const void *a, const void *b)
{
    const Ref *x = a, *y = b;
    int c;
    if ((c = strcmp(x->nom, y->nom)) || (c = strcmp(x->fichier, y->fichier)) || (c = strcmp(x->fonction, y->fonction))) return c;
    return x->ligne - y->ligne;
}
static void table(void)
{
    qsort(r, nr, sizeof *r, compare);
    fprintf(o, "%-16s %-20s %-16s %s\n", "SYMBOLE", "FICHIER", "FONCTION", "LIGNE");
    for (int i = 0; i < nr; ) {
        int col = fprintf(o, "%-16s %-20s %-16s", r[i].nom, r[i].fichier, *r[i].fonction ? r[i].fonction : "-");
        int j = i, precedente = -1, marquee = 0;
        for (; j < nr && !strcmp(r[j].nom, r[i].nom) && !strcmp(r[j].fichier, r[i].fichier) && !strcmp(r[j].fonction, r[i].fonction); j++) {
            if (r[j].ligne == precedente && (marquee || !r[j].def)) continue;
            precedente = r[j].ligne; marquee = r[j].def;
            char t[24];
            int l = snprintf(t, sizeof t, " %s%d", r[j].def ? "*" : "", r[j].ligne);
            if (col + l > large) col = fprintf(o, "\n%54s", "") - 1;
            fputs(t, o);
            col += l;
        }
        fputc('\n', o);
        i = j;
    }
    nr = 0;
}
int main(int ac, char **av)
{
    int c, ensemble = 0, statut = 0;
    o = stdout;
    const char *sortie = NULL;
    while ((c = getopt(ac, av, "cD:I:o:sU:w:")) != -1) switch (c) {
        case 'c': ensemble = 1; break;
        case 'o': sortie = optarg; break;
        case 's': muet = 1; break;
        case 'w': if (atoi(optarg) >= 51) large = atoi(optarg); break;
        case 'D': case 'I': case 'U': break;            /* le preprocesseur n'est pas execute */
        default: goto usage;
    }
    if (optind >= ac) {
    usage:
        fputs("usage: cxref [-cs] [-o fichier] [-w colonnes] [-D nom] [-I dossier] [-U nom] fichier ...\n", stderr);
        return 2;
    }
    if (sortie && !(o = fopen(sortie, "w"))) { perror(sortie); return 1; }
    for (int i = optind; i < ac; i++) {
        courant = av[i];
        if (!ensemble && !muet) fprintf(o, "%s :\n\n", courant);
        if (lit_source(courant)) { fprintf(stderr, "cxref: %s : illisible\n", courant); statut = 1; continue; }
        analyse(voit);
        if (!ensemble) table();
    }
    if (ensemble) table();
    return fflush(o) ? 1 : statut;
}
