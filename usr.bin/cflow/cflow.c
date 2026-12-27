/* cflow : graphe des appels d'un programme C */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include "../lecture_c.h"

typedef struct fn { char *nom, *type, *fichier; int ligne, defini, fonction, appele, vu; struct fn **va; int na; } Fn;
static Fn **fns;
static int nf, inverse, avec_donnees, avec_souligne, profondeur_max = 1 << 30, compteur;
static const char *courant;
static Fn *cherche(const char *nom)
{
    for (int i = 0; i < nf; i++) if (!strcmp(fns[i]->nom, nom)) return fns[i];
    fns = mem(fns, (nf + 1) * sizeof *fns);
    Fn *f = mem(NULL, sizeof *f);
    memset(f, 0, sizeof *f);
    f->nom = copie(nom, strlen(nom));
    return fns[nf++] = f;
}
static void lien(Fn *a, Fn *b)
{
    for (int i = 0; i < a->na; i++) if (a->va[i] == b) return;
    a->va = mem(a->va, (a->na + 1) * sizeof *a->va);
    a->va[a->na++] = b;
}
static void voit(int genre, const char *nom, int ligne, int def, const char *fonction, const char *type)
{
    if (*nom == '_' && !avec_souligne) return;
    if (genre == 'f' || (genre == 'v' && def && avec_donnees)) {
        Fn *f = cherche(nom);
        f->defini = 1; f->fonction = genre == 'f'; f->ligne = ligne;
        f->fichier = copie(courant, strlen(courant)); f->type = copie(type, strlen(type));
    } else if (genre == 'c' && *fonction && (*fonction != '_' || avec_souligne)) {
        lien(cherche(fonction), cherche(nom));
    } else if (genre == 'r' && avec_donnees && !def && *fonction) {
        for (int i = 0; i < nf; i++) if (!strcmp(fns[i]->nom, nom) && fns[i]->defini && !fns[i]->fonction) lien(cherche(fonction), fns[i]);
    }
}
static void ecrit(Fn *f, int prof)
{
    if (prof >= profondeur_max) return;
    printf("%d ", ++compteur);
    for (int i = 0; i < prof; i++) putchar('\t');
    if (f->vu) { printf("%s: %d\n", f->nom, f->vu); return; }
    f->vu = compteur;
    if (f->defini) printf("%s: %s%s, <%s %d>\n", f->nom, f->type, f->fonction ? "()" : "", f->fichier, f->ligne);
    else printf("%s: <>\n", f->nom);
    for (int i = 0; i < f->na; i++) ecrit(f->va[i], prof + 1);
}
static int compare(const void *a, const void *b) { return strcmp((*(Fn *const *)a)->nom, (*(Fn *const *)b)->nom); }
int main(int ac, char **av)
{
    int c, statut = 0;
    while ((c = getopt(ac, av, "d:D:i:I:rU:")) != -1) switch (c) {
        case 'd': if (atoi(optarg) > 0) profondeur_max = atoi(optarg); break;
        case 'i': if (!strcmp(optarg, "x")) avec_donnees = 1; else if (!strcmp(optarg, "_")) avec_souligne = 1; break;
        case 'r': inverse = 1; break;
        case 'D': case 'I': case 'U': break;            /* le preprocesseur n'est pas execute */
        default: goto usage;
    }
    if (optind >= ac) {
    usage:
        fputs("usage: cflow [-r] [-d n] [-i x|_] [-D nom] [-I dossier] [-U nom] fichier ...\n", stderr);
        return 2;
    }
    for (int i = optind; i < ac; i++) {
        courant = av[i];
        if (lit_source(courant)) { fprintf(stderr, "cflow: %s : illisible\n", courant); statut = 1; continue; }
        analyse(voit);
    }
    if (inverse) {
        /* chaque fonction, suivie de ceux qui l'appellent */
        Fn **inv = mem(NULL, nf * sizeof *inv);
        int *n = mem(NULL, nf * sizeof *n);
        for (int i = 0; i < nf; i++) n[i] = 0;
        for (int i = 0; i < nf; i++) inv[i] = fns[i];
        Fn ***anciens = mem(NULL, nf * sizeof *anciens);
        int *na = mem(NULL, nf * sizeof *na);
        for (int i = 0; i < nf; i++) { anciens[i] = fns[i]->va; na[i] = fns[i]->na; fns[i]->va = NULL; fns[i]->na = 0; }
        for (int i = 0; i < nf; i++) for (int k = 0; k < na[i]; k++) lien(anciens[i][k], fns[i]);
        qsort(inv, nf, sizeof *inv, compare);
        for (int i = 0; i < nf; i++) ecrit(inv[i], 0);
    } else {
        for (int i = 0; i < nf; i++) for (int k = 0; k < fns[i]->na; k++) if (fns[i]->va[k] != fns[i]) fns[i]->va[k]->appele = 1;
        for (int i = 0; i < nf; i++) if (!strcmp(fns[i]->nom, "main")) ecrit(fns[i], 0);
        for (int i = 0; i < nf; i++) if (fns[i]->defini && !fns[i]->appele && !fns[i]->vu) ecrit(fns[i], 0);
        for (int i = 0; i < nf; i++) if (fns[i]->defini && !fns[i]->vu) ecrit(fns[i], 0);     /* les cycles */
    }
    return fflush(stdout) ? 1 : statut;
}
