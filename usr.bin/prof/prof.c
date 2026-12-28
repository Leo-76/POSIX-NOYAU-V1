/* prof programme [argument ...] : execute le programme et repartit son temps de calcul par fonction.
   Le noyau releve l'adresse executee a chaque tic (100 fois par seconde). */
#include <libc.h>
#include <debogue.h>
#include <symboles.h>

int main(int ac, char **av)
{
    if (ac < 2) { dprintf(2, "usage: prof programme [argument ...]\n"); return 2; }
    char chemin[PATH_MAX], releve[64];
    if (strchr(av[1], '/')) snprintf(chemin, sizeof chemin, "%s", av[1]);
    else snprintf(chemin, sizeof chemin, "/bin/%s", av[1]);
    snprintf(releve, sizeof releve, "/tmp/prof.%d", getpid());
    int fd = open(releve, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) { perror(releve); return 1; }
    close(fd);
    pid_t fils = fork();
    if (fils < 0) { perror("prof: fork"); return 1; }
    if (!fils) {
        if (syscall(SYS_prof, (long)releve, 0, 0)) { perror("prof"); _exit(126); }
        execv(chemin, av + 1);
        perror(chemin);
        _exit(127);
    }
    int statut;
    if (waitpid(fils, &statut, 0) < 0) { perror("prof: wait"); return 1; }
    static struct prof_case c[16384];
    char magie[8];
    size_t n = 0;
    fd = open(releve, O_RDONLY);
    if (fd >= 0 && read(fd, magie, 8) == 8 && !memcmp(magie, PROF_MAGIE, 8))
        while (n < sizeof c / sizeof *c && read(fd, &c[n], sizeof *c) == sizeof *c) n++;
    if (fd >= 0) close(fd);
    unlink(releve);
    struct programme p;
    if (programme_lit(chemin, &p)) { dprintf(2, "prof: %s : pas un programme\n", chemin); return 1; }
    unsigned long *t = calloc(p.ns + 1, sizeof *t), total = 0;
    for (size_t i = 0; i < n; i++) {
        long k = programme_cherche(&p, c[i].adresse + PROF_CASE / 2);
        t[k < 0 ? p.ns : k] += c[i].nombre;
        total += c[i].nombre;
    }
    printf("%lu releve(s), soit %.2f s de calcul\n", total, (double)total / sysconf(_SC_CLK_TCK));
    if (!p.ns) puts("(pas de table des symboles : lier avec ld)");
    for (int ligne = 0; total && ligne < 20; ligne++) {
        long max = 0;
        for (long k = 1; k <= p.ns; k++) if (t[k] > t[max]) max = k;
        if (!t[max]) break;
        printf("%5.1f%%  %s\n", 100.0 * t[max] / total, max < p.ns ? p.s[max].nom : "?");
        t[max] = 0;
    }
    return WIFEXITED(statut) ? WEXITSTATUS(statut) : 1;
}
