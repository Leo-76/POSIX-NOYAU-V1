/* jeux : un seul programme pour tous les jeux, choisi par le nom sous lequel il est lance */
#include "jeux.h"

static const struct { const char *nom; int (*f)(int, char **); } jeux[] = {
#define J(n) { #n, jeu_##n }
    J(arithmetic), J(moo), J(hangman), J(anagram), J(bj), J(quiz), J(fortune), J(maze), J(bcd), J(ppt),
    J(fish), J(grotte), J(ttt), J(cubic), J(reversi), J(checkers), J(backgammon), J(chess),
};
static unsigned long etat;
int alea(int n)
{
    etat = etat * 6364136223846793005UL + 1442695040888963407UL;
    return (int)((etat >> 33) % (unsigned)n);
}
int demande(const char *invite, char *t, int taille)
{
    printf("%s", invite);
    fflush(stdout);
    if (!fgets(t, taille, stdin)) { putchar('\n'); return 0; }
    char *d = t;
    while (*d == ' ' || *d == '\t') d++;
    memmove(t, d, strlen(d) + 1);
    size_t n = strlen(t);
    while (n && (t[n - 1] == '\n' || t[n - 1] == ' ' || t[n - 1] == '\r')) t[--n] = 0;
    for (char *s = t; *s; s++) *s = tolower((unsigned char)*s);
    return strcmp(t, "fin") != 0;
}
int main(int ac, char **av)
{
    const char *g = getenv("GRAINE");
    etat = g ? strtoul(g, NULL, 10) : (unsigned long)time(NULL) * 2654435761UL + getpid();
    alea(2);
    const char *nom = strrchr(av[0], '/');
    nom = nom ? nom + 1 : av[0];
    if (!strcmp(nom, "jeux") && ac > 1) nom = av[1], av++, ac--;
    for (size_t i = 0; i < sizeof jeux / sizeof *jeux; i++)
        if (!strcmp(nom, jeux[i].nom)) return jeux[i].f(ac, av);
    printf("usage: jeux nom ; les noms :");
    for (size_t i = 0; i < sizeof jeux / sizeof *jeux; i++) printf(" %s", jeux[i].nom);
    putchar('\n');
    return 2;
}
