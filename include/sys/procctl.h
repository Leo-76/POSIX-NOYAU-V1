/* procctl, a la maniere de BSD : reglages d'un processus (sous-ensemble) */
#ifndef SYS_PROCCTL_H
#define SYS_PROCCTL_H
#ifndef K_H                  /* le noyau a deja ses types par abi.h */
#include "../libc.h"
#endif

/* commandes */
#define PROC_REAP_ACQUIRE       1   /* adopter les orphelins de ses descendants */
#define PROC_REAP_RELEASE       2
#define PROC_REAP_STATUS        3   /* data : struct procctl_reaper_status * */
#define PROC_REAP_KILL          4   /* data : struct procctl_reaper_kill * */
#define PROC_TRACE_CTL          5   /* data : int *, PROC_TRACE_CTL_* */
#define PROC_TRACE_STATUS       6   /* data : int * : -1 interdit, 0 libre, sinon pid du traceur */
#define PROC_PDEATHSIG_CTL      7   /* data : int *, signal recu a la mort du pere (0 : aucun) */
#define PROC_PDEATHSIG_STATUS   8
#define PROC_NO_NEW_PRIVS_CTL   9   /* data : int *, PROC_NO_NEW_PRIVS_ENABLE (sans retour) */
#define PROC_NO_NEW_PRIVS_STATUS 10

#define PROC_TRACE_CTL_ENABLE       1
#define PROC_TRACE_CTL_DISABLE      2   /* cesse au prochain execve */
#define PROC_TRACE_CTL_DISABLE_EXEC 3   /* se garde a travers execve */
#define PROC_NO_NEW_PRIVS_ENABLE    1
#define PROC_NO_NEW_PRIVS_DISABLE   2

#define REAPER_STATUS_OWNED     1       /* le processus adopte lui-meme */
#define REAPER_STATUS_REALINIT  2       /* le faucheur est init */
struct procctl_reaper_status {
    unsigned int rs_flags, rs_children, rs_descendants;
    pid_t rs_reaper;                    /* le faucheur dont depend le processus */
};

#define REAPER_KILL_CHILDREN    1       /* seulement les fils directs */
struct procctl_reaper_kill {
    int rk_sig;
    unsigned int rk_flags, rk_killed;   /* rk_killed : processus signales */
    pid_t rk_fpid;                      /* premier refus, ou -1 */
};

/* idtype : P_PID seulement ; id 0 designe le processus courant */
int procctl(int idtype, int id, int cmd, void *data);
#endif
