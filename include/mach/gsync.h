/* gsync, a la maniere de GNU Mach : attendre tant qu'un mot garde une valeur,
   et reveiller ceux qui attendent sur son adresse ; non compatible binaire */
#ifndef MACH_GSYNC_H
#define MACH_GSYNC_H
#include "message.h"

#define KERN_INVALID_ADDRESS 1
#define KERN_INTERRUPTED 14
#define KERN_TIMEDOUT 27

#define GSYNC_SHARED    0x01    /* mot en memoire partagee entre processus */
#define GSYNC_QUAD      0x02    /* deux mots compares, ou ecrits */
#define GSYNC_TIMED     0x04    /* msec borne l'attente */
#define GSYNC_BROADCAST 0x08    /* reveiller tous ceux qui attendent */
#define GSYNC_MUTATE    0x10    /* ecrire la valeur avant de reveiller */

/* operations de l'appel gsync */
#define GSYNC_OP_ATTEND  1
#define GSYNC_OP_REVEIL  2
#define GSYNC_OP_DEPLACE 3
struct gsync_appel {
    int op, flags;
    unsigned int *adresse, *autre;
    unsigned int val1, val2, msec;
};

/* task : mach_task_self() ; rendent un code KERN_ */
kern_return_t gsync_wait(mach_port_t task, unsigned int *addr, unsigned int val1, unsigned int val2,
                         unsigned int msec, int flags);
kern_return_t gsync_wake(mach_port_t task, unsigned int *addr, unsigned int val, int flags);
kern_return_t gsync_requeue(mach_port_t task, unsigned int *src, unsigned int *dst, int wake_one, int flags);
#endif
