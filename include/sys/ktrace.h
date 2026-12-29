/* ktrace, a la maniere de BSD : le noyau ecrit des enregistrements binaires sur
   ce que fait un processus ; kdump les relit (sous-ensemble) */
#ifndef SYS_KTRACE_H
#define SYS_KTRACE_H

/* operations */
#define KTROP_SET           0   /* ajouter des points */
#define KTROP_CLEAR         1   /* en retirer ; pid -1 : tous les processus permis */
#define KTROP_CLEARFILE     2   /* arreter tout ce qui ecrit dans le fichier */
#define KTRFLAG_DESCEND     4   /* aussi les descendants actuels */

/* genres d'enregistrements */
#define KTR_SYSCALL     1
#define KTR_SYSRET      2
#define KTR_NAMEI       3       /* les donnees sont le chemin, sans zero final */
#define KTR_PSIG        4
#define KTR_USER        5       /* les donnees viennent d'utrace */

#define KTRFAC_SYSCALL  (1 << KTR_SYSCALL)
#define KTRFAC_SYSRET   (1 << KTR_SYSRET)
#define KTRFAC_NAMEI    (1 << KTR_NAMEI)
#define KTRFAC_PSIG     (1 << KTR_PSIG)
#define KTRFAC_USER     (1 << KTR_USER)
#define KTRFAC_INHERIT  (1 << 30)       /* les fils a venir sont releves aussi */
#define KTRFAC_TOUS     (KTRFAC_SYSCALL | KTRFAC_SYSRET | KTRFAC_NAMEI | KTRFAC_PSIG | KTRFAC_USER)

#define KTR_USER_MAXLEN 256

struct ktr_header {
    int ktr_len;                /* octets de donnees qui suivent */
    short ktr_type, ktr_vide;
    int ktr_pid, ktr_tid;
    long ktr_sec, ktr_usec;
    char ktr_comm[32];
};
struct ktr_syscall { long ktr_code; unsigned long ktr_args[4]; };
struct ktr_sysret { long ktr_code, ktr_error, ktr_retval; };
struct ktr_psig { int ktr_signo, ktr_code; unsigned long ktr_action; };    /* 0 : par defaut, 1 : ignore */

/* le fichier doit exister ; pid negatif : un groupe de processus */
int ktrace(const char *tracefile, int ops, int trpoints, int pid);
/* ajoute un enregistrement du programme s'il est releve ; sinon sans effet */
int utrace(const void *addr, unsigned long len);
#endif
