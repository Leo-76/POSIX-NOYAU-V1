/* vm_stat [intervalle] : occupation de la memoire, en pages */
#include "libc.h"
#include <mach/mach_host.h>

static int releve(struct vm_statistics *m)
{
    mach_msg_type_number_t n = HOST_VM_INFO_COUNT;
    if (host_statistics(mach_host_self(), HOST_VM_INFO, (host_info_t)m, &n) != KERN_SUCCESS) {
        dprintf(2, "vm_stat: le noyau ne repond pas\n");
        return 1;
    }
    return 0;
}

int main(int ac, char **av)
{
    struct vm_statistics m;
    long page = sysconf(_SC_PAGESIZE), pause_ = 0;
    if (ac == 2) {
        char *p;
        pause_ = strtol(av[1], &p, 10);
        if (*p || pause_ <= 0) ac = 3;
    }
    if (ac > 2) { dprintf(2, "usage: vm_stat [intervalle]\n"); return 1; }
    if (releve(&m)) return 1;
    if (!pause_) {
        printf("Occupation de la memoire (pages de %ld octets)\n", page);
        printf("Pages totales : %u\nPages libres  : %u\nPages prises  : %u\n",
               m.free_count + m.active_count, m.free_count, m.active_count);
        printf("Defauts de page : %u\nPages lues d'un fichier : %u\nPages donnees : %u\n"
               "Pages rendues : %u\nPages copiees par fork : %u\n",
               m.faults, m.pageins, m.zero_fill_count, m.releases, m.fork_copies);
        return 0;
    }
    printf("%10s %10s %10s %10s\n", "libres", "prises", "defauts", "copiees");
    for (;;) {                                  /* jusqu'a interruption */
        printf("%10u %10u %10u %10u\n", m.free_count, m.active_count, m.faults, m.fork_copies);
        if (fflush(stdout)) return 1;
        sleep(pause_);
        if (releve(&m)) return 1;
    }
}
