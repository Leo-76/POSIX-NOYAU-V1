/* procstat [-h] [-s|-t|-v|-f|-i] (-a | pid...) : ce que le noyau sait d'un processus */
#include <libc.h>
#include <signal.h>
#include <sys/user.h>

#define NB 192
static int sans_titre;
static void titre(const char *t) { if (!sans_titre) puts(t); sans_titre = 1; }

static int base(int pid)
{
    struct kinfo_proc k;
    if (kinfo_getproc(pid, &k)) return -1;
    static const char lettres[] = "srnpkt";
    char d[8];
    for (int i = 0; i < 6; i++) d[i] = k.ki_flags >> i & 1 ? lettres[i] : '-';
    d[6] = 0;
    titre("  PID  PPID  PGID   SID ETAT THR DESC DRAPEAUX COMMANDE");
    printf("%5d %5d %5d %5d %c    %3d %4d %s   %s\n", k.ki_pid, k.ki_ppid, k.ki_pgid, k.ki_sid, k.ki_stat,
           k.ki_nthreads, k.ki_nfds, d, k.ki_comm);
    return 0;
}

static int identites(int pid)
{
    struct kinfo_proc k;
    if (kinfo_getproc(pid, &k)) return -1;
    titre("  PID  EUID  RUID SVUID  EGID  RGID SVGID COMMANDE         GROUPES");
    printf("%5d %5u %5u %5u %5u %5u %5u %-16s ", k.ki_pid, k.ki_uid, k.ki_ruid, k.ki_svuid, k.ki_gid, k.ki_rgid,
           k.ki_svgid, k.ki_comm);
    for (int i = 0; i < k.ki_ngroups && i < 16; i++) printf("%s%u", i ? "," : "", k.ki_groups[i]);
    puts(k.ki_ngroups ? "" : "-");
    return 0;
}

static int fils_execution(int pid)
{
    static struct kinfo_thread t[NB];
    int n = kinfo_getthreads(pid, t, NB);
    if (n < 0) return -1;
    titre("  PID   TID ETAT POLITIQUE PRIO     TEMPS");
    static const char *const pol[] = { "autre", "fifo", "rr" };
    for (int i = 0; i < n && i < NB; i++)
        printf("%5d %5d %c    %-9s %4d %6lu.%02lu\n", pid, t[i].kt_tid, t[i].kt_stat, pol[t[i].kt_policy % 3], t[i].kt_prio,
               t[i].kt_runtime / 100, t[i].kt_runtime % 100);
    return 0;
}

static int memoire(int pid)
{
    static struct kinfo_vmentry v[NB];
    int n = kinfo_getvmmap(pid, v, NB);
    if (n < 0) return -1;
    titre("  PID      DEBUT        FIN PROT PARTAGE GENRE");
    static const char *const genre[] = { "?", "programme", "tas", "pile", "anonyme", "fichier", "shm" };
    for (int i = 0; i < n && i < NB; i++)
        printf("%5d 0x%08lx 0x%08lx %c%c%c  %-7s %s\n", pid, v[i].kve_start, v[i].kve_end,
               v[i].kve_protection & 1 ? 'r' : '-', v[i].kve_protection & 2 ? 'w' : '-', v[i].kve_protection & 4 ? 'x' : '-',
               v[i].kve_shared ? "oui" : "non", genre[v[i].kve_type < 7 ? v[i].kve_type : 0]);
    return 0;
}

static int fichiers(int pid)
{
    static struct kinfo_file f[NB];
    int n = kinfo_getfile(pid, f, NB);
    if (n < 0) return -1;
    titre("  PID FD GENRE    MODE  CLOEXEC REF    INODE  POSITION");
    static const char *const genre[] = { "?", "fichier", "dossier", "tube", "prise", "term", "kqueue" };
    for (int i = 0; i < n && i < NB; i++) {
        int acces = f[i].kf_flags & O_ACCMODE;
        printf("%5d %2d %-8s %-5s %-7s %3d %8lu %9lu\n", pid, f[i].kf_fd, genre[f[i].kf_type < 7 ? f[i].kf_type : 0],
               acces == O_RDONLY ? "r" : acces == O_WRONLY ? "w" : "rw", f[i].kf_cloexec ? "oui" : "non", f[i].kf_ref,
               f[i].kf_ino, f[i].kf_offset);
    }
    return 0;
}

static int signaux(int pid)
{
    static struct kinfo_sigact s[NSIG];
    int n = kinfo_getsigacts(pid, s, NSIG);
    if (n < 0) return -1;
    titre("  PID SIGNAL     ACTION     ATTENTE");
    for (int i = 0; i < n && i < NSIG; i++) {
        char nom[16];
        if (sig2str(s[i].ks_signo, nom)) continue;
        /* les signaux temps reel ne sont montres que s'ils sont regles ou en attente */
        if (s[i].ks_signo >= SIGRTMIN && !s[i].ks_handler && !s[i].ks_pending) continue;
        printf("%5d %-10s %-10s %s\n", pid, nom, s[i].ks_handler == 0 ? "defaut" : s[i].ks_handler == 1 ? "ignore" : "intercepte",
               s[i].ks_pending ? "oui" : "-");
    }
    return 0;
}

static int usage(void) { dprintf(2, "usage: procstat [-h] [-s|-t|-v|-f|-i] (-a | pid...)\n"); return 1; }

int main(int ac, char **av)
{
    int (*montre)(int) = base;
    int tous = 0, c, erreur = 0, modes = 0;
    while ((c = getopt(ac, av, "ahstvfi")) != -1) {
        if (c == 'a') tous = 1;
        else if (c == 'h') sans_titre = 1;
        else if (c == 's') montre = identites, modes++;
        else if (c == 't') montre = fils_execution, modes++;
        else if (c == 'v') montre = memoire, modes++;
        else if (c == 'f') montre = fichiers, modes++;
        else if (c == 'i') montre = signaux, modes++;
        else return usage();
    }
    if (modes > 1 || tous == (optind < ac)) return usage();
    if (tous) {
        static struct procinfo p[NB];
        long n = syscall(SYS_procliste, (long)p, NB, 0);
        for (long i = 0; i < n; i++) montre(p[i].pid);    /* les processus refuses ou termines sont passes */
        return 0;
    }
    for (int i = optind; i < ac; i++) {
        char *fin;
        long pid = strtol(av[i], &fin, 10);
        if (*fin || pid <= 0) return usage();
        if (montre((int)pid)) { dprintf(2, "procstat: %ld: %s\n", pid, strerror(errno)); erreur = 1; }
    }
    return fflush(stdout) ? 1 : erreur;
}
