/* f77 [-S] [-o sortie] fichier.f|fichier.r ... ; sous le nom ratfor : traduit du Ratfor sur la sortie.
   Le code produit passe par as puis ld, avec /usr/lib/f77.o et la bibliotheque C. */
#include "f77.h"

FILE *asmf;
void *plus(void *p, size_t n)
{
    p = realloc(p, n ? n : 1);
    if (!p) { dprintf(2, "f77: memoire insuffisante\n"); exit(1); }
    return p;
}
static int lance(char *const av[])
{
    int s;
    pid_t p = fork();
    if (p < 0) { perror("f77: fork"); return 1; }
    if (!p) { execv(av[0], av); perror(av[0]); _exit(127); }
    if (waitpid(p, &s, 0) < 0) return 1;
    return !WIFEXITED(s) || WEXITSTATUS(s);
}
int main(int ac, char **av)
{
    const char *nom = strrchr(av[0], '/');
    if (!strcmp(nom ? nom + 1 : av[0], "ratfor")) return cmd_ratfor(ac, av);
    const char *sortie = NULL;
    int seulement = 0, i = 1;
    for (; i < ac && av[i][0] == '-'; i++) {
        if (!strcmp(av[i], "-S")) seulement = 1;
        else if (!strcmp(av[i], "-o") && i + 1 < ac) sortie = av[++i];
        else break;
    }
    if (i >= ac || av[i][0] == '-') { dprintf(2, "usage: f77 [-S] [-o sortie] fichier.f ...\n"); return 2; }
    char s[64], o[64];
    snprintf(s, sizeof s, "/tmp/f77.%d.s", getpid());
    snprintf(o, sizeof o, "/tmp/f77.%d.o", getpid());
    const char *asmn = seulement ? (sortie ? sortie : "a.s") : s;
    asmf = fopen(asmn, "w");
    if (!asmf) { perror(asmn); return 1; }
    int erreurs = 0;
    for (; i < ac; i++) {
        FILE *e = fopen(av[i], "r");
        if (!e) { perror(av[i]); erreurs++; continue; }
        size_t n = strlen(av[i]);
        if (n > 2 && !strcmp(av[i] + n - 2, ".r")) {
            FILE *t = tmpfile();
            if (!t) { perror("f77: fichier temporaire"); return 1; }
            erreurs += ratfor_traduit(e, t, av[i]);
            fclose(e);
            rewind(t);
            e = t;
        }
        f77_compile(e, av[i]);
        fclose(e);
    }
    erreurs += f77_termine();
    if (fclose(asmf)) { perror(asmn); erreurs++; }
    int r = erreurs != 0;
    if (!r && !seulement) {
        char *a[] = { "/bin/as", "-o", o, s, NULL };
        char *l[] = { "/bin/ld", "-o", (char *)(sortie ? sortie : "a.out"), o, "/usr/lib/f77.o", "/usr/lib/c17.o", NULL };
        r = lance(a) || lance(l);
    }
    if (!seulement) unlink(s), unlink(o);
    else if (r) unlink(asmn);
    return r;
}
