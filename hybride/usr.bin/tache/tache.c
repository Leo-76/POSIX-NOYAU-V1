/* tache pid : un processus vu par Mach (la tache : memoire, fils) et vu par BSD (kinfo_proc) */
#include <libc.h>
#include <mach/vm.h>
#include <sys/user.h>

int main(int ac, char **av)
{
    char *fin = "";
    long pid = ac == 2 ? strtol(av[1], &fin, 10) : 0;
    if (ac != 2 || *fin || pid <= 0) { dprintf(2, "usage: tache pid\n"); return 2; }
    struct kinfo_proc p;
    if (kinfo_getproc((int)pid, &p)) { dprintf(2, "tache: %ld : processus absent\n", pid); return 1; }
    printf("BSD  : %s, pere %d, groupe %d, uid %u, etat %c\n", p.ki_comm, p.ki_ppid, p.ki_pgid, p.ki_uid, p.ki_stat);
    printf("BSD  : %d descripteurs, %d fils, %lu Ko d'adresses\n", p.ki_nfds, p.ki_nthreads, p.ki_size >> 10);
    task_t t;
    struct task_basic_info b;
    mach_msg_type_number_t n = TASK_BASIC_INFO_COUNT;
    if (task_for_pid(mach_task_self(), (int)pid, &t) != KERN_SUCCESS
        || task_info(t, TASK_BASIC_INFO, (task_info_t)&b, &n) != KERN_SUCCESS) {
        puts("Mach : tache d'un autre utilisateur, non lisible");
        return 0;
    }
    printf("Mach : %d fils, %lu Ko virtuels, %lu Ko presents\n", b.thread_count, b.virtual_size >> 10, b.resident_size >> 10);
    return 0;
}
