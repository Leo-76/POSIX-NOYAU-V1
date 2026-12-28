/* learn [sujet [numero]] : des lecons dans /usr/share/learn/sujet/N. Le texte s'affiche, on tape des commandes,
   puis "pret" verifie. Une ligne "#prepare cmd" prepare le dossier de travail, "#verif cmd" dit si c'est reussi. */
#include "liaison.h"

#define RACINE "/usr/share/learn"

static int shell(const char *cmd)
{
    int s;
    pid_t p = fork();
    if (p < 0) return -1;
    if (!p) { execl("/bin/sh", "sh", "-c", cmd, (char *)0); _exit(127); }
    if (waitpid(p, &s, 0) < 0) return -1;
    return WIFEXITED(s) ? WEXITSTATUS(s) : -1;
}
/* 1 : lecon suivante ; 0 : on arrete ; -1 : elle n'existe pas */
static int lecon(const char *sujet, int numero)
{
    char nom[PATH_MAX], l[512], verif[512] = "false", saisie[512];
    snprintf(nom, sizeof nom, RACINE "/%s/%d", sujet, numero);
    FILE *f = fopen(nom, "r");
    if (!f) return -1;
    printf("\n--- %s, lecon %d ---\n", sujet, numero);
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0;
        if (!strncmp(l, "#verif ", 7)) snprintf(verif, sizeof verif, "%s", l + 7);
        else if (!strncmp(l, "#prepare ", 9)) shell(l + 9);
        else puts(l);
    }
    fclose(f);
    for (;;) {
        printf("learn> ");
        fflush(stdout);
        if (!fgets(saisie, sizeof saisie, stdin)) return 0;
        saisie[strcspn(saisie, "\n")] = 0;
        if (!strcmp(saisie, "fin")) return 0;
        if (!strcmp(saisie, "passe")) return 1;
        if (!strcmp(saisie, "pret")) {
            if (!shell(verif)) { puts("Juste."); return 1; }
            puts("Pas encore. Essaie de nouveau, ou tape passe.");
        } else if (!strncmp(saisie, "cd ", 3)) {
            if (chdir(saisie + 3)) perror(saisie + 3);
        } else if (*saisie) {
            fflush(stdout);
            shell(saisie);
        }
    }
}
int cmd_learn(int ac, char **av)
{
    if (ac == 1) {
        DIR *d = opendir(RACINE);
        if (!d) { perror(RACINE); return 1; }
        puts("Sujets (learn sujet [numero]) :");
        for (struct dirent *e; (e = readdir(d)); ) if (e->d_name[0] != '.') printf("    %s\n", e->d_name);
        closedir(d);
        return 0;
    }
    if (ac > 3 || strchr(av[1], '/') || av[1][0] == '.') { dprintf(2, "usage: learn [sujet [numero]]\n"); return 2; }
    char dossier[] = "/tmp/learn.XXXXXX";
    if (!mkdtemp(dossier) || chdir(dossier)) { perror("learn"); return 1; }
    int n = ac == 3 ? atoi(av[2]) : 1, r = 1, premier = n;
    while (r == 1 && (r = lecon(av[1], n)) == 1) n++;
    if (r < 0 && n == premier) dprintf(2, "learn: pas de lecon %d pour %s\n", n, av[1]);
    else if (r < 0) printf("\nFin des lecons sur %s.\n", av[1]);
    if (!chdir("/tmp")) {
        char c[64];
        snprintf(c, sizeof c, "rm -rf %s", dossier);
        shell(c);
    }
    puts("Au revoir.");
    return r < 0 && n == premier;
}
