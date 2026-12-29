/* semaphores a la maniere de Mach ; non compatible binaire avec Mach ni XNU.
   Un semaphore appartient au processus qui l'a cree et disparait avec lui ; son
   nom vaut dans tout le systeme : les processus du meme utilisateur, et root,
   peuvent l'attendre et le signaler. */
#ifndef MACH_SEMAPHORE_H
#define MACH_SEMAPHORE_H
#include "clock.h"

typedef unsigned int semaphore_t;
typedef int sync_policy_t;
#define SYNC_POLICY_FIFO 0
#define SEMAPHORE_MAX 32                /* dans tout le systeme */

/* operations de l'appel */
#define SEMA_CREE 1
#define SEMA_DETRUIT 2
#define SEMA_SIGNALE 3
#define SEMA_SIGNALE_TOUS 4
#define SEMA_ATTEND 5                   /* autre non nul : signale d'abord */
#define SEMA_SANS_DELAI (~0UL)
struct semaphore_appel {
    int op, valeur;
    semaphore_t nom, autre;
    unsigned long delai;                /* nanosecondes */
    semaphore_t *rendu;
};

kern_return_t semaphore_create(mach_port_t task, semaphore_t *semaphore, int policy, int value);
kern_return_t semaphore_destroy(mach_port_t task, semaphore_t semaphore);
kern_return_t semaphore_signal(semaphore_t semaphore);
kern_return_t semaphore_signal_all(semaphore_t semaphore);
kern_return_t semaphore_wait(semaphore_t semaphore);
kern_return_t semaphore_timedwait(semaphore_t semaphore, mach_timespec_t wait_time);
kern_return_t semaphore_wait_signal(semaphore_t wait, semaphore_t signal);
#endif
