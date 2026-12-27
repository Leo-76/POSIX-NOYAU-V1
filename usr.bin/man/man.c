/* man [-k] nom... : affiche les pages de /usr/share/man/man1 ; -k cherche dans leurs resumes.
   Une page est un texte simple : la premiere ligne est "nom - resume". */
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/wait.h>
#include <unistd.h>

#define PAGES "/usr/share/man/man1"

static int contient(const char *s, const char *mot)
{
    size_t n = strlen(mot);
    for (; *s; s++) if (!strncasecmp(s, mot, n)) return 1;
    return 0;
}

static int cherche(int ac, char **av, int i)
{
    DIR *d = opendir(PAGES);
    if (!d) { perror(PAGES); return 1; }
    struct dirent *e; int trouve = 0;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char chemin[512], ligne[256];
        snprintf(chemin, sizeof chemin, "%s/%s", PAGES, e->d_name);
        FILE *f = fopen(chemin, "r");
        if (!f) continue;
        if (fgets(ligne, sizeof ligne, f))
            for (int k = i; k < ac; k++) if (contient(ligne, av[k])) { fputs(ligne, stdout); trouve = 1; break; }
        fclose(f);
    }
    closedir(d);
    return !trouve;
}

/* sur un terminal la page passe par $PAGER, ou more */
static int montre(const char *chemin)
{
    FILE *f = fopen(chemin, "r");
    if (!f) return -1;
    if (isatty(1)) {
        fclose(f);
        const char *p = getenv("PAGER");
        if (!p || !*p) p = "more";
        fflush(stdout);
        pid_t fils = fork();
        if (!fils) { execlp("sh", "sh", "-c", "$1 \"$2\"", "man", p, chemin, (char *)NULL); perror("sh"); _exit(127); }
        int etat = 0;
        if (fils < 0 || waitpid(fils, &etat, 0) < 0) return 1;
        return !WIFEXITED(etat) || WEXITSTATUS(etat);
    }
    int c;
    while ((c = fgetc(f)) != EOF) putchar(c);
    fclose(f);
    return 0;
}

int main(int ac, char **av)
{
    int k = 0, i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (strcmp(av[i], "-k")) { fprintf(stderr, "usage: man [-k] nom...\n"); return 2; }
        k = 1;
    }
    if (i >= ac) { fprintf(stderr, "usage: man [-k] nom...\n"); return 2; }
    if (k) return cherche(ac, av, i);
    int statut = 0;
    for (; i < ac; i++) {
        char chemin[512];
        int r = -1;
        if (!strchr(av[i], '/')) { snprintf(chemin, sizeof chemin, "%s/%s.1", PAGES, av[i]); r = montre(chemin); }
        if (r < 0) { fprintf(stderr, "man: pas de page pour %s\n", av[i]); statut = 1; }
        else if (r) statut = 1;
    }
    return statut;
}
