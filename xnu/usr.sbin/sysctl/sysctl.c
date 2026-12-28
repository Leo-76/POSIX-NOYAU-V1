/* sysctl [-n] -a | nom... : valeurs du noyau, en lecture seule */
#include "libc.h"

static struct { const char *nom; char val[72]; } t[16];
static int n;

static void texte(const char *nom, const char *v) { t[n].nom = nom; snprintf(t[n++].val, sizeof t[0].val, "%s", v); }
static void nombre(const char *nom, unsigned long v) { t[n].nom = nom; snprintf(t[n++].val, sizeof t[0].val, "%lu", v); }

int main(int ac, char **av)
{
    int i = 1, tout = 0, nu = 0, erreur = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++)
        for (char *p = av[i] + 1; *p; p++) {
            if (*p == 'a') tout = 1;
            else if (*p == 'n') nu = 1;
            else goto usage;
        }
    if (tout ? i < ac : i == ac) goto usage;
    struct utsname u;
    struct meminfo m;
    if (uname(&u) || syscall(SYS_meminfo, (long)&m, 0, 0)) { perror("sysctl"); return 1; }
    long page = sysconf(_SC_PAGESIZE);
    texte("kern.ostype", u.sysname);
    texte("kern.osrelease", u.release);
    texte("kern.version", u.version);
    texte("kern.hostname", u.nodename);
    nombre("kern.num_files", m.fichiers);
    texte("hw.machine", u.machine);
    nombre("hw.ncpu", 1);               /* le noyau n'en utilise qu'un */
    nombre("hw.pagesize", page);
    nombre("hw.memsize", m.pages_totales * page);
    nombre("vm.page_count", m.pages_totales);
    nombre("vm.page_free_count", m.pages_libres);
    nombre("vfs.num_vnodes", m.inodes);
    for (int k = 0; tout && k < n; k++)
        nu ? puts(t[k].val) : printf("%s: %s\n", t[k].nom, t[k].val);
    for (; i < ac; i++) {
        if (strchr(av[i], '=')) { dprintf(2, "sysctl: %s: les valeurs sont en lecture seule\n", av[i]); erreur = 1; continue; }
        int k = 0;
        while (k < n && strcmp(t[k].nom, av[i])) k++;
        if (k == n) { dprintf(2, "sysctl: %s: nom inconnu\n", av[i]); erreur = 1; }
        else if (nu) puts(t[k].val);
        else printf("%s: %s\n", t[k].nom, t[k].val);
    }
    return fflush(stdout) ? 1 : erreur;
usage:
    dprintf(2, "usage: sysctl [-n] -a | nom...\n");
    return 1;
}
