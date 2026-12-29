/* proccontrol -m trace|nonewprivs|reaper (-q | -s enable|disable) [-k] [-p pid | commande [arg...]]
   regle un processus avec procctl */
#include "libc.h"
#include <sys/procctl.h>
#include <sys/wait.h>

enum { TRACE, PRIVS, FAUCHEUR };

static int usage(void)
{
    dprintf(2, "usage: proccontrol -m trace|nonewprivs|reaper (-q | -s enable|disable) [-k] [-p pid | commande [arg...]]\n");
    return 1;
}

static int echec(const char *quoi) { dprintf(2, "proccontrol: %s: %s\n", quoi, strerror(errno)); return 1; }

static int montre(int mode, int pid)
{
    int v;
    if (mode == FAUCHEUR) {
        struct procctl_reaper_status s;
        if (procctl(P_PID, pid, PROC_REAP_STATUS, &s)) return echec("etat");
        printf("%s, faucheur %d, %u fils, %u descendants\n", s.rs_flags & REAPER_STATUS_OWNED ? "faucheur" : "ordinaire",
               s.rs_reaper, s.rs_children, s.rs_descendants);
    } else if (mode == TRACE) {
        if (procctl(P_PID, pid, PROC_TRACE_STATUS, &v)) return echec("etat");
        if (v > 0) printf("trace par %d\n", v);
        else puts(v ? "disabled" : "enabled");
    } else {
        if (procctl(P_PID, pid, PROC_NO_NEW_PRIVS_STATUS, &v)) return echec("etat");
        puts(v == PROC_NO_NEW_PRIVS_ENABLE ? "enabled" : "disabled");
    }
    return 0;
}

/* lance la commande comme fils d'un faucheur, puis attend tous ses descendants */
static int fauche(char **commande, int tue)
{
    if (procctl(P_PID, 0, PROC_REAP_ACQUIRE, NULL)) return echec("faucheur");
    pid_t fils = fork();
    if (fils < 0) return echec("fork");
    if (!fils) {
        execvp(commande[0], commande);
        echec(commande[0]);
        _exit(127);
    }
    signal(SIGINT, SIG_IGN);
    int e, code = 0, autres = 0;
    for (pid_t p; (p = wait(&e)) > 0 || errno == EINTR; ) {
        if (p == fils) {
            code = WIFEXITED(e) ? WEXITSTATUS(e) : 128 + WTERMSIG(e);
            struct procctl_reaper_kill k = { SIGKILL, 0, 0, -1 };
            if (tue) procctl(P_PID, 0, PROC_REAP_KILL, &k);
        } else if (p > 0) autres++;
    }
    if (autres) dprintf(2, "proccontrol: %d orphelin%s recueilli%s\n", autres, autres > 1 ? "s" : "", autres > 1 ? "s" : "");
    return code;
}

int main(int ac, char **av)
{
    int mode = -1, q = 0, s = 0, pid = -1, tue = 0, c;
    while ((c = getopt(ac, av, "+m:qs:p:k")) != -1) {
        if (c == 'm') mode = !strcmp(optarg, "trace") ? TRACE : !strcmp(optarg, "nonewprivs") ? PRIVS
                           : !strcmp(optarg, "reaper") ? FAUCHEUR : -1;
        else if (c == 'q') q = 1;
        else if (c == 's') s = !strcmp(optarg, "enable") ? 1 : !strcmp(optarg, "disable") ? 2 : -1;
        else if (c == 'p') pid = atoi(optarg);
        else if (c == 'k') tue = 1;
        else return usage();
    }
    if (mode < 0 || s < 0 || q + (s != 0) != 1) return usage();
    char **commande = av + optind;
    int a_commande = optind < ac;
    if (pid >= 0 && a_commande) return usage();
    if (q) return a_commande ? usage() : montre(mode, pid < 0 ? getppid() : pid);
    if (mode == FAUCHEUR) return s == 1 && a_commande && pid < 0 ? fauche(commande, tue) : usage();
    if (tue || (pid < 0 && !a_commande)) return usage();
    int cible = pid < 0 ? 0 : pid, v, demande;
    if (mode == TRACE) {
        demande = PROC_TRACE_CTL;
        v = s == 1 ? PROC_TRACE_CTL_ENABLE : PROC_TRACE_CTL_DISABLE_EXEC;
    } else {
        demande = PROC_NO_NEW_PRIVS_CTL;
        v = s == 1 ? PROC_NO_NEW_PRIVS_ENABLE : PROC_NO_NEW_PRIVS_DISABLE;
    }
    if (procctl(P_PID, cible, demande, &v)) return echec("reglage");
    if (!a_commande) return 0;
    execvp(commande[0], commande);
    echec(commande[0]);
    return 127;
}
