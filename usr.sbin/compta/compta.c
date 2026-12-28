/* accton sa ac last pstat iostat : un seul programme, choisi par son nom */
#include <libc.h>
#include <compta.h>
#include <pwd.h>

#define JOURNAL "/var/log/pacct"

static const char *nom_de(unsigned uid)
{
    static char t[16];
    struct passwd *p = getpwuid(uid);
    if (p) return p->pw_name;
    snprintf(t, sizeof t, "%u", uid);
    return t;
}
static double secondes(unsigned long tics) { return (double)tics / sysconf(_SC_CLK_TCK); }
/* le journal entier en memoire ; -1 : illisible */
static long charge(const char *fichier, struct compta **t)
{
    int fd = open(fichier, O_RDONLY);
    struct stat st;
    if (fd < 0 || fstat(fd, &st)) { perror(fichier); return -1; }
    long n = st.st_size / sizeof **t;
    *t = malloc(n ? n * sizeof **t : 1);
    size_t lu = 0, total = n * sizeof **t;
    while (*t && lu < total) {
        ssize_t k = read(fd, (char *)*t + lu, total - lu);
        if (k <= 0) break;
        lu += k;
    }
    close(fd);
    if (!*t) return -1;
    return lu / sizeof **t;
}
static int accton(int ac, char **av)
{
    if (ac > 2) { dprintf(2, "usage: accton [fichier]\n"); return 2; }
    if (ac == 2) {
        int fd = open(av[1], O_WRONLY | O_CREAT, 0644);
        if (fd < 0) { perror(av[1]); return 1; }
        close(fd);
    }
    if (syscall(SYS_acct, ac == 2 ? (long)av[1] : 0, 0, 0)) { perror("accton"); return 1; }
    return 0;
}
/* sa : par commande (ou par utilisateur avec -u), nombre, temps ecoule et temps de calcul */
static int sa(int ac, char **av)
{
    int par_uid = ac > 1 && !strcmp(av[1], "-u"), i = 1 + par_uid;
    if (ac > i + 1) { dprintf(2, "usage: sa [-u] [fichier]\n"); return 2; }
    struct compta *t;
    long n = charge(ac > i ? av[i] : JOURNAL, &t);
    if (n < 0) return 1;
    struct ligne { char cle[16]; long n; unsigned long duree, calcul; } *l = calloc(n ? n : 1, sizeof *l);
    long nl = 0;
    for (long k = 0; k < n; k++) {
        char cle[16];
        t[k].nom[sizeof t[k].nom - 1] = 0;
        snprintf(cle, sizeof cle, "%s", par_uid ? nom_de(t[k].uid) : t[k].nom);
        long j = 0;
        while (j < nl && strcmp(l[j].cle, cle)) j++;
        if (j == nl) strcpy(l[nl++].cle, cle);
        l[j].n++; l[j].duree += t[k].duree; l[j].calcul += t[k].utime + t[k].stime;
    }
    printf("%-16s %8s %12s %12s\n", par_uid ? "utilisateur" : "commande", "nombre", "duree (s)", "calcul (s)");
    for (long k = 0; k < nl; k++) {
        long max = k;                                     /* les plus frequentes d'abord */
        for (long j = k + 1; j < nl; j++) if (l[j].n > l[max].n) max = j;
        struct ligne x = l[k]; l[k] = l[max]; l[max] = x;
        printf("%-16s %8ld %12.2f %12.2f\n", l[k].cle, l[k].n, secondes(l[k].duree), secondes(l[k].calcul));
    }
    return 0;
}
/* ac : temps de connexion, d'apres les processus qui menaient une session */
static int ac_(int ac, char **av)
{
    int detail = ac > 1 && !strcmp(av[1], "-p"), i = 1 + detail;
    if (ac > i + 1) { dprintf(2, "usage: ac [-p] [fichier]\n"); return 2; }
    struct compta *t;
    long n = charge(ac > i ? av[i] : JOURNAL, &t);
    if (n < 0) return 1;
    unsigned long total = 0;
    for (long k = 0; k < n; k++) {
        if (!(t[k].drapeaux & COMPTA_SESSION)) continue;
        total += t[k].duree;
        if (!detail) continue;
        int deja = 0;
        for (long j = 0; j < k; j++) deja |= (t[j].drapeaux & COMPTA_SESSION) && t[j].uid == t[k].uid;
        if (deja) continue;
        unsigned long s = 0;
        for (long j = k; j < n; j++) if ((t[j].drapeaux & COMPTA_SESSION) && t[j].uid == t[k].uid) s += t[j].duree;
        printf("%-16s %10.2f s\n", nom_de(t[k].uid), secondes(s));
    }
    printf("total %.2f s\n", secondes(total));
    return 0;
}
/* last : les sessions terminees, la plus recente d'abord */
static int last(int ac, char **av)
{
    const char *fichier = JOURNAL, *qui = NULL;
    for (int i = 1; i < ac; i++) {
        if (!strcmp(av[i], "-f") && i + 1 < ac) fichier = av[++i];
        else if (av[i][0] != '-' && !qui) qui = av[i];
        else { dprintf(2, "usage: last [-f fichier] [nom]\n"); return 2; }
    }
    struct compta *t;
    long n = charge(fichier, &t);
    if (n < 0) return 1;
    while (n-- > 0) {
        if (!(t[n].drapeaux & COMPTA_SESSION)) continue;
        const char *u = nom_de(t[n].uid);
        if (qui && strcmp(qui, u)) continue;
        char date[32];
        time_t d = t[n].debut;
        strftime(date, sizeof date, "%Y-%m-%d %H:%M", gmtime(&d));
        t[n].nom[sizeof t[n].nom - 1] = 0;
        printf("%-10s %-12s %s  %.2f s\n", u, t[n].nom, date, secondes(t[n].duree));
    }
    return 0;
}
static int etat(struct etat_machine *e)
{
    if (syscall(SYS_etat, (long)e, 0, 0)) { perror("etat"); return -1; }
    return 0;
}
static int pstat(void)
{
    struct etat_machine e;
    if (etat(&e)) return 1;
    printf("processus        %lu / %lu\nfils             %lu / %lu\nfichiers ouverts %lu / %lu\ninodes           %lu / %lu\n"
           "prises           %lu / %lu\npages libres     %lu / %lu\n", e.processus, e.processus_max, e.fils, e.fils_max,
           e.fichiers, e.fichiers_max, e.inodes, e.inodes_max, e.prises, e.prises_max, e.pages_libres, e.pages);
    return 0;
}
static int iostat(int ac, char **av)
{
    int attente = ac > 1 ? atoi(av[1]) : 0, fois = ac > 2 ? atoi(av[2]) : ac > 1 ? 5 : 1;
    if (ac > 3 || (ac > 1 && attente < 1) || fois < 1) { dprintf(2, "usage: iostat [secondes [fois]]\n"); return 2; }
    struct etat_machine e, avant = { 0 };
    printf("%10s %10s %6s %6s %6s\n", "lus (Ko)", "ecrits", "util%", "noyau%", "repos%");
    for (int i = 0; i < fois; i++) {
        if (i) sleep(attente);
        if (etat(&e)) return 1;
        unsigned long u = e.utilisateur - avant.utilisateur, s = e.noyau - avant.noyau, r = e.repos - avant.repos, t = u + s + r;
        if (!t) t = 1;
        printf("%10lu %10lu %6lu %6lu %6lu\n", (e.lus - avant.lus) / 2, (e.ecrits - avant.ecrits) / 2, 100 * u / t, 100 * s / t, 100 * r / t);
        avant = e;
    }
    return 0;
}
int main(int ac, char **av)
{
    const char *nom = strrchr(av[0], '/');
    nom = nom ? nom + 1 : av[0];
    if (!strcmp(nom, "compta") && ac > 1) nom = av[1], av++, ac--;
    if (!strcmp(nom, "accton")) return accton(ac, av);
    if (!strcmp(nom, "sa")) return sa(ac, av);
    if (!strcmp(nom, "ac")) return ac_(ac, av);
    if (!strcmp(nom, "last")) return last(ac, av);
    if (!strcmp(nom, "pstat")) return pstat();
    if (!strcmp(nom, "iostat")) return iostat(ac, av);
    dprintf(2, "usage: compta accton|sa|ac|last|pstat|iostat [argument ...]\n");
    return 2;
}
