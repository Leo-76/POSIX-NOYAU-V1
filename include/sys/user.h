/* description des processus, a la maniere de BSD (kinfo_proc) ; non compatible
   binaire avec BSD */
#ifndef SYS_USER_H
#define SYS_USER_H
#ifndef K_H                  /* le noyau a deja ses types par abi.h */
#include "../libc.h"
#endif

/* ki_flags */
#define P_SUGID         0x01    /* identites changees : issetugid */
#define P_REAPER        0x02
#define P_NOTRACE       0x04
#define P_NONEWPRIVS    0x08
#define P_KTRACE        0x10
#define P_TRACED        0x20    /* suivi par ptrace */

struct kinfo_proc {
    int ki_pid, ki_ppid, ki_pgid, ki_sid;
    unsigned int ki_uid, ki_ruid, ki_svuid, ki_gid, ki_rgid, ki_svgid;
    int ki_ngroups;
    unsigned int ki_groups[16];
    int ki_nthreads, ki_nfds, ki_nice;
    char ki_stat;               /* R, S, T ou Z */
    int ki_flags, ki_pdeathsig;
    unsigned long ki_size, ki_runtime;      /* octets d'adresses ; temps en tics (100 par seconde) */
    char ki_comm[32];
};
struct kinfo_thread { int kt_tid; char kt_stat; int kt_policy, kt_prio; unsigned long kt_runtime; };
/* kve_type */
#define KVME_TYPE_PROGRAMME 1
#define KVME_TYPE_TAS       2
#define KVME_TYPE_PILE      3
#define KVME_TYPE_ANONYME   4
#define KVME_TYPE_FICHIER   5
#define KVME_TYPE_PARTAGE   6   /* memoire partagee System V */
struct kinfo_vmentry { unsigned long kve_start, kve_end, kve_offset, kve_ino; int kve_protection, kve_type, kve_shared; };
/* kf_type */
#define KF_TYPE_VNODE   1
#define KF_TYPE_DIR     2
#define KF_TYPE_PIPE    3
#define KF_TYPE_SOCKET  4
#define KF_TYPE_CHR     5
#define KF_TYPE_KQUEUE  6
struct kinfo_file { int kf_fd, kf_type, kf_flags, kf_cloexec, kf_ref; unsigned long kf_ino, kf_offset, kf_size; };
struct kinfo_sigact { int ks_signo, ks_flags, ks_pending; unsigned long ks_handler; };    /* 0 : defaut, 1 : ignore */

/* demandes de l'appel kinfo */
#define KINFO_PROC      1
#define KINFO_THREADS   2
#define KINFO_VMMAP     3
#define KINFO_FILES     4
#define KINFO_SIGS      5

/* kinfo_getproc rend 0 ; les autres, le nombre d'entrees (au plus max rangees) ;
   -1 et errno en cas d'erreur. Sauf kinfo_getproc : root ou son propre processus. */
int kinfo_getproc(int pid, struct kinfo_proc *p);
int kinfo_getthreads(int pid, struct kinfo_thread *t, int max);
int kinfo_getvmmap(int pid, struct kinfo_vmentry *v, int max);
int kinfo_getfile(int pid, struct kinfo_file *f, int max);
int kinfo_getsigacts(int pid, struct kinfo_sigact *s, int max);
#endif
