/* informations sur les taches (processus) et leurs fils, a la maniere de Mach ;
   non compatible binaire. On ne voit que les processus de son utilisateur
   (tous pour root). */
#ifndef MACH_TASK_H
#define MACH_TASK_H
#include "message.h"

typedef mach_port_t task_t, thread_t, thread_act_t;
typedef thread_t *thread_act_array_t;
typedef int task_flavor_t, thread_flavor_t;
typedef int *task_info_t, *thread_info_t;
typedef struct { int seconds, microseconds; } time_value_t;

#define TASK_BASIC_INFO 5
struct task_basic_info {
    unsigned long virtual_size, resident_size;          /* octets */
    time_value_t user_time, system_time;
    int suspend_count;                                  /* 1 si le processus est arrete */
    int thread_count;
};
#define TASK_BASIC_INFO_COUNT ((mach_msg_type_number_t)(sizeof(struct task_basic_info) / sizeof(int)))

#define THREAD_BASIC_INFO 3
#define TH_STATE_RUNNING 1
#define TH_STATE_STOPPED 2
#define TH_STATE_WAITING 3
struct thread_basic_info {
    time_value_t cpu_time;              /* programme et noyau ensemble */
    int policy, priority;               /* SCHED_OTHER, SCHED_FIFO, SCHED_RR */
    int run_state;
    int thread_id;                      /* comme gettid */
};
#define THREAD_BASIC_INFO_COUNT ((mach_msg_type_number_t)(sizeof(struct thread_basic_info) / sizeof(int)))

/* noms des taches et des fils : ce ne sont pas des ports a messages */
#define MACH_TASK_SOI 1u
#define MACH_TASK_PID 0x40000000u
#define MACH_THREAD_TID 0x20000000u
#define TASK_THREADS_MAX 128

struct liste_fils { unsigned int n; thread_t noms[TASK_THREADS_MAX]; };

/* operations de l'appel */
#define TACHE_INFO 1
#define TACHE_FILS 2
#define FIL_INFO 3
#define TACHE_REGION 4

thread_t mach_thread_self(void);
kern_return_t task_for_pid(mach_port_t target, int pid, task_t *task);
kern_return_t pid_for_task(task_t task, int *pid);
kern_return_t task_info(task_t task, task_flavor_t flavor, task_info_t info, mach_msg_type_number_t *count);
/* la liste est a rendre par vm_deallocate */
kern_return_t task_threads(task_t task, thread_act_array_t *list, mach_msg_type_number_t *count);
kern_return_t thread_info(thread_t thread, thread_flavor_t flavor, thread_info_t info, mach_msg_type_number_t *count);
#endif
