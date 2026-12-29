/* taskinfo pid : la tache d'un processus et ses fils */
#include "libc.h"
#include <mach/vm.h>

int main(int ac, char **av)
{
    char *fin = "";
    long pid = ac == 2 ? strtol(av[1], &fin, 10) : 0;
    if (ac != 2 || *fin || pid <= 0) { dprintf(2, "usage: taskinfo pid\n"); return 1; }
    task_t t;
    struct task_basic_info b;
    mach_msg_type_number_t n = TASK_BASIC_INFO_COUNT, nb;
    thread_t *fils;
    if (task_for_pid(mach_task_self(), pid, &t) != KERN_SUCCESS
        || task_info(t, TASK_BASIC_INFO, (task_info_t)&b, &n) != KERN_SUCCESS
        || task_threads(t, &fils, &nb) != KERN_SUCCESS) {
        dprintf(2, "taskinfo: %ld: processus absent ou d'un autre utilisateur\n", pid);
        return 1;
    }
    printf("memoire virtuelle : %lu Ko\nmemoire presente : %lu Ko\n", b.virtual_size >> 10, b.resident_size >> 10);
    printf("temps programme : %d.%02d s\ntemps noyau : %d.%02d s\n", b.user_time.seconds, b.user_time.microseconds / 10000,
           b.system_time.seconds, b.system_time.microseconds / 10000);
    printf("arrete : %s\nfils : %d\n", b.suspend_count ? "oui" : "non", b.thread_count);
    static const char *const etats[] = { "?", "pret", "arrete", "endormi" };
    static const char *const politiques[] = { "OTHER", "FIFO", "RR" };
    for (unsigned i = 0; i < nb; i++) {
        struct thread_basic_info f;
        mach_msg_type_number_t m = THREAD_BASIC_INFO_COUNT;
        if (thread_info(fils[i], THREAD_BASIC_INFO, (thread_info_t)&f, &m) != KERN_SUCCESS) continue;
        printf("  fil %d : %s, %s %d, processeur %d.%02d s\n", f.thread_id, etats[f.run_state], politiques[f.policy],
               f.priority, f.cpu_time.seconds, f.cpu_time.microseconds / 10000);
    }
    vm_deallocate(mach_task_self(), (vm_address_t)fils, nb * sizeof *fils);
    return fflush(stdout) != 0;
}
