/* shuf [-n nombre] [-r] [fichier] | shuf -e mot... | shuf -i debut-fin : lignes dans un ordre au hasard */
#include "libc.h"
#include <unistd.h>

static char **l;
static size_t n, cap;

static void ajoute(char *s)
{
    if (n == cap && !(l = realloc(l, (cap = cap ? 2 * cap : 64) * sizeof *l))) goto plein;
    if ((l[n++] = s)) return;
plein:
    dprintf(2, "shuf: memoire insuffisante\n"); exit(1);
}
static unsigned long hasard(unsigned long borne)     /* de 0 a borne-1, sans biais */
{
    unsigned long v, limite = -borne % borne;
    do if (getentropy(&v, sizeof v)) { perror("shuf"); exit(1); } while (v < limite);
    return v % borne;
}
static int usage(void)
{
    dprintf(2, "usage: shuf [-n nombre] [-r] [fichier | -e mot... | -i debut-fin]\n");
    return 1;
}

int main(int ac, char **av)
{
    long nombre = -1, debut = 0, fin = -1;
    int i = 1, mots = 0, intervalle = 0, repete = 0;
    char *p;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-e")) mots = 1;
        else if (!strcmp(av[i], "-r")) repete = 1;
        else if (!strcmp(av[i], "-n") && i + 1 < ac) {
            nombre = strtol(av[++i], &p, 10);
            if (*p || p == av[i] || nombre < 0) return usage();
        } else if (!strcmp(av[i], "-i") && i + 1 < ac) {
            debut = strtol(av[++i], &p, 10);
            if (*p != '-' || p == av[i]) return usage();
            char *q = p + 1;
            fin = strtol(q, &p, 10);
            if (*p || p == q || fin < debut - 1 || fin - debut > 1000000) return usage();
            intervalle = 1;
        } else return usage();
    }
    if (mots && intervalle) return usage();
    if (mots) for (; i < ac; i++) ajoute(av[i]);
    else if (intervalle) {
        if (i < ac) return usage();
        for (long v = debut; v <= fin; v++) { char t[24]; snprintf(t, sizeof t, "%ld", v); ajoute(strdup(t)); }
    } else {
        if (ac - i > 1) return usage();
        FILE *f = i < ac && strcmp(av[i], "-") ? fopen(av[i], "r") : stdin;
        if (!f) { perror(av[i]); return 1; }
        char *ligne = NULL; size_t taille = 0; ssize_t lu;
        while ((lu = getline(&ligne, &taille, f)) > 0) {
            if (ligne[lu - 1] == '\n') ligne[lu - 1] = 0;
            ajoute(strdup(ligne));
        }
    }
    if (repete) {
        if (!n && nombre != 0) { dprintf(2, "shuf: aucune ligne a repeter\n"); return 1; }
        for (long k = 0; nombre < 0 || k < nombre; k++) if (puts(l[hasard(n)]) < 0) return 1;
    } else {
        size_t voulu = nombre < 0 || (size_t)nombre > n ? n : (size_t)nombre;
        for (size_t k = 0; k < voulu; k++) {
            size_t j = k + hasard(n - k);
            char *t = l[k]; l[k] = l[j]; l[j] = t;
            puts(l[k]);
        }
    }
    return fflush(stdout) ? 1 : 0;
}
