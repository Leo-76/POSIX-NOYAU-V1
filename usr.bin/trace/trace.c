/* trace [-o fichier] commande [argument...] : les appels systeme de la commande et de ses fils */
#include <libc.h>
#include <unistd.h>
#include "noms.h"

static const char *nom_appel(long n)
{
    for (size_t i = 0; i < sizeof noms / sizeof *noms; i++) if (noms[i].num == n) return noms[i].nom;
    return NULL;
}
static void met_en_forme(FILE *lu, int sortie)
{
    char l[256];
    while (fgets(l, sizeof l, lu)) {
        l[strcspn(l, "\n")] = 0;
        char *p = l;
        long pid = strtol(p, &p, 10), num = strtol(p, &p, 10);
        unsigned long a = strtoul(p, &p, 16), b = strtoul(p, &p, 16), c = strtoul(p, &p, 16);
        long r = (long)strtoul(p, &p, 16);
        if (*p == ' ') p++;
        const char *nom = nom_appel(num);
        dprintf(sortie, "%ld ", pid);
        if (nom) dprintf(sortie, "%s(", nom); else dprintf(sortie, "appel_%ld(", num);
        if (*p) dprintf(sortie, "\"%s\", ", p);
        dprintf(sortie, "0x%lx, 0x%lx, 0x%lx) = ", a, b, c);
        if (r < 0 && r > -4096) dprintf(sortie, "-1 (%s)\n", strerror((int)-r));
        else if (r > 0xfffff || r < 0) dprintf(sortie, "0x%lx\n", (unsigned long)r);
        else dprintf(sortie, "%ld\n", r);
    }
}
int main(int ac, char **av)
{
    const char *vers = NULL; int i = 1;
    if (i + 1 < ac && !strcmp(av[i], "-o")) { vers = av[i + 1]; i += 2; }
    if (i < ac && !strcmp(av[i], "--")) i++;
    if (i >= ac) { dprintf(2, "usage: trace [-o fichier] commande [argument...]\n"); return 2; }
    char brut[64];
    snprintf(brut, sizeof brut, "/tmp/trace.%d", (int)getpid());
    int fd = open(brut, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) { dprintf(2, "trace: %s : %s\n", brut, strerror(errno)); return 1; }
    pid_t fils = fork();
    if (!fils) {
        if (syscall(SYS_trace, fd, 0, 0)) { dprintf(2, "trace: %s\n", strerror(errno)); _exit(126); }
        close(fd);
        execvp(av[i], av + i);
        dprintf(2, "trace: %s : %s\n", av[i], strerror(errno));
        _exit(127);
    }
    close(fd);
    int statut = 0;
    if (fils < 0 || waitpid(fils, &statut, 0) < 0) { dprintf(2, "trace: %s\n", strerror(errno)); unlink(brut); return 1; }
    int sortie = vers ? open(vers, O_WRONLY | O_CREAT | O_TRUNC, 0644) : 2;
    FILE *lu = fopen(brut, "r");
    if (sortie < 0 || !lu) { dprintf(2, "trace: %s\n", strerror(errno)); unlink(brut); return 1; }
    met_en_forme(lu, sortie);
    fclose(lu);
    unlink(brut);
    return WIFEXITED(statut) ? WEXITSTATUS(statut) : 128 + WTERMSIG(statut);
}
