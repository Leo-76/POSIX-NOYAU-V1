/* ctags : index des definitions d'un source C */
#include <libc.h>
#include <posix.h>
#include <unistd.h>
#include "../lecture_c.h"

typedef struct { char *nom, *fichier, *texte; int ligne; } Marque;
static Marque *m;
static int nm, typedefs, liste;
static const char *courant;
static void ajoute(const char *nom, const char *fichier, const char *texte, int ligne)
{
    m = mem(m, (nm + 1) * sizeof *m);
    m[nm++] = (Marque){ copie(nom, strlen(nom)), copie(fichier, strlen(fichier)), copie(texte, strlen(texte)), ligne };
}
static void voit(int genre, const char *nom, int ligne, int def, const char *fonction, const char *type)
{
    (void)fonction; (void)type;
    if (!(genre == 'f' || (genre == 'm' && def == 2) || (genre == 't' && typedefs) || (genre == 's' && def && typedefs))) return;
    const char *l = ligne <= nls ? lignes_src[ligne - 1] : "";
    char n[512];
    if (!strcmp(nom, "main")) {                     /* main porte le nom du fichier : Mfichier */
        const char *b = strrchr(courant, '/');
        b = b ? b + 1 : courant;
        const char *point = strrchr(b, '.');
        snprintf(n, sizeof n, "M%.*s", (int)(point ? point - b : (long)strlen(b)), b);
        nom = n;
    }
    ajoute(nom, courant, l, ligne);
}
static int compare(const void *a, const void *b)
{
    const Marque *x = a, *y = b;
    int r = strcmp(x->nom, y->nom);
    return r ? r : strcmp(x->fichier, y->fichier);
}
static void usage(void) { fputs("usage: ctags [-a] [-f fichier] fichier ...\n       ctags -x fichier ...\n", stderr); exit(2); }
int main(int ac, char **av)
{
    const char *sortie = "tags";
    int c, ajout = 0, statut = 0;
    while ((c = getopt(ac, av, "af:tx")) != -1) switch (c) {
        case 'a': ajout = 1; break;
        case 'f': sortie = optarg; break;
        case 't': typedefs = 1; break;
        case 'x': liste = 1; break;
        default: usage();
    }
    if (optind >= ac) usage();
    typedefs = 1;
    for (int i = optind; i < ac; i++) {
        courant = av[i];
        if (lit_source(courant)) { fprintf(stderr, "ctags: %s : illisible\n", courant); statut = 1; continue; }
        analyse(voit);
    }
    if (liste) {
        qsort(m, nm, sizeof *m, compare);
        for (int i = 0; i < nm; i++) printf("%-16s %4d %-16s %s\n", m[i].nom, m[i].ligne, m[i].fichier, m[i].texte);
        return fflush(stdout) ? 1 : statut;
    }
    /* les lignes d'index : nom, fichier, motif de recherche */
    char **l = NULL;
    int n = 0;
    FILE *f = ajout ? fopen(sortie, "r") : NULL;
    if (f) {
        char *s = NULL;
        size_t cap = 0;
        ssize_t k;
        while ((k = getline(&s, &cap, f)) > 0) {
            if (s[k - 1] == '\n') s[k - 1] = 0;
            l = mem(l, (n + 1) * sizeof *l);
            l[n++] = copie(s, strlen(s));
        }
        fclose(f);
    }
    for (int i = 0; i < nm; i++) {
        size_t cap = strlen(m[i].nom) + strlen(m[i].fichier) + 2 * strlen(m[i].texte) + 16;
        char *s = mem(NULL, cap);
        int k = snprintf(s, cap, "%s\t%s\t/^", m[i].nom, m[i].fichier);
        for (const char *p = m[i].texte; *p; p++) { if (*p == '/' || *p == '\\') s[k++] = '\\'; s[k++] = *p; }
        strcpy(s + k, "$/");
        l = mem(l, (n + 1) * sizeof *l);
        l[n++] = s;
    }
    for (int i = 1; i < n; i++) {                   /* tri par insertion, stable */
        char *x = l[i];
        int j = i;
        for (; j && strcmp(l[j - 1], x) > 0; j--) l[j] = l[j - 1];
        l[j] = x;
    }
    f = fopen(sortie, "w");
    if (!f) { perror(sortie); return 1; }
    for (int i = 0; i < n; i++) fprintf(f, "%s\n", l[i]);
    return fclose(f) ? 1 : statut;
}
