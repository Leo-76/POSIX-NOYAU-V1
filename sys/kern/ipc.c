/* IPC System V : files de messages, ensembles de semaphores, segments de memoire partagee.
   Le noyau n'est pas preemptible : chaque operation est atomique entre deux attentes. */
#include "k.h"
#include "ipc/msgctl_.c"
#include "ipc/msgsnd_.c"
#include "ipc/msgrcv_.c"
#include "ipc/semctl_.c"
#include "ipc/semop_.c"
#include "ipc/shm_detache_tout.c"
#include "ipc/shmctl_.c"
#include "ipc/ipc_appel.c"
#include "ipc/ipc_fin.c"
