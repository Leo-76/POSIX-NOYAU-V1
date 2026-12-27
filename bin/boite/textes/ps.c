#include "../diff.h"
static int fait_ps(int ac, char **av)
{
    int tous = 0, complet = 0;
    for (int i = 1; i < ac; i++) for (char *p = av[i] + (av[i][0] == '-'); *p; p++) {
        if (*p == 'e' || *p == 'A' || *p == 'a') tous = 1; else if (*p == 'f') complet = 1;
        else { dprintf(2, "usage: ps [-aAef]\n"); return 2; }
    }
    static struct procinfo v[128];
    long n = syscall(SYS_procliste, (long)v, 128, 0), hz = sysconf(_SC_CLK_TCK);
    if (n < 0) { echec("ps"); return 1; }
    int sid = 0;
    for (long i = 0; i < n; i++) if (v[i].pid == getpid()) sid = v[i].sid;
    puts(complet ? "  UID   PID  PPID     TIME CMD" : "  PID     TIME CMD");
    for (long i = 0; i < n; i++) {
        if (!tous && v[i].sid != sid) continue;
        long s = v[i].temps / (hz > 0 ? hz : 100);
        if (complet) printf("%5u %5d %5d ", v[i].uid, v[i].pid, v[i].ppid); else printf("%5d ", v[i].pid);
        printf("%02ld:%02ld:%02ld %s%s\n", s / 3600, s / 60 % 60, s % 60, v[i].nom, v[i].zombie ? " <defunct>" : "");
    }
    return 0;
}
