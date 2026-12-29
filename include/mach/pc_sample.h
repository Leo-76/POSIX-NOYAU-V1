/* releve du compteur de programme, a la maniere de GNU Mach ; non compatible
   binaire. Une tache est un processus, designee par son numero (0 : soi-meme). */
#ifndef MACH_PC_SAMPLE_H
#define MACH_PC_SAMPLE_H
#include "message.h"

#define PC_SAMPLE_MAX 512               /* derniers releves gardes par tache */
#define PC_SAMPLE_TACHES 4              /* taches relevees a la fois */

struct sampled_pc {
    unsigned int id;                    /* numero du fil */
    unsigned long pc;                   /* adresse executee en mode programme */
};

/* operations de l'appel pc_sample */
#define PC_OP_DEBUT 1
#define PC_OP_FIN   2
#define PC_OP_LIT   3
struct pc_appel {
    int op, pid;
    unsigned int *tick_usec, *seqno, *nombre;
    struct sampled_pc *pcs;
};

kern_return_t task_enable_pc_sampling(int pid, unsigned int *tick_usec);
kern_return_t task_disable_pc_sampling(int pid);
/* copie au plus *count releves arrives depuis *seqno, avance *seqno et met *count */
kern_return_t task_get_sampled_pcs(int pid, unsigned int *seqno, struct sampled_pc *pcs, unsigned int *count);
#endif
