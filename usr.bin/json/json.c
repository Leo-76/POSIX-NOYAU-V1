/* json [-c] [-q chemin] [fichier] : verifie, met en forme ou extrait */
#include <libc.h>
#include <json.h>

int main(int ac, char **av)
{
    int i = 1, retrait = 2;
    const char *chemin = NULL;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "-c")) retrait = 0;
        else if (!strcmp(av[i], "-q") && i + 1 < ac) chemin = av[++i];
        else goto usage;
    }
    if (ac - i > 1) goto usage;
    FILE *f = i < ac ? fopen(av[i], "r") : stdin;
    if (!f) { perror(av[i]); return 2; }
    size_t n = 0, cap = 4096;
    char *t = malloc(cap);
    while (t) {
        n += fread(t + n, 1, cap - 1 - n, f);
        if (n < cap - 1) break;
        t = realloc(t, cap *= 2);
    }
    if (!t || ferror(f)) { perror("json"); return 2; }
    t[n] = 0;
    size_t ou = 0;
    struct json *j = strlen(t) == n ? json_analyse(t, &ou) : NULL;
    if (!j) { dprintf(2, "json: texte incorrect a l'octet %lu\n", (unsigned long)(strlen(t) == n ? ou : strlen(t))); return 1; }
    const struct json *v = chemin ? json_cherche(j, chemin) : j;
    if (!v) { dprintf(2, "json: chemin absent : %s\n", chemin); return 1; }
    /* une chaine extraite est ecrite telle quelle, pour les scripts */
    if (chemin && v->genre == JSON_CHAINE) fputs(v->texte, stdout);
    else json_ecrit(v, stdout, retrait);
    putchar('\n');
    json_libere(j);
    return fflush(stdout) ? 2 : 0;
usage:
    dprintf(2, "usage: json [-c] [-q chemin] [fichier]\n");
    return 2;
}
