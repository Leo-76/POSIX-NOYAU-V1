/* vm_stat [intervalle] : occupation de la memoire, en pages */
#include "libc.h"

static int releve(struct meminfo *m)
{
    if (syscall(SYS_meminfo, (long)m, 0, 0)) { perror("vm_stat"); return 1; }
    return 0;
}

int main(int ac, char **av)
{
    struct meminfo m;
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
        printf("Pages totales : %lu\nPages libres  : %lu\nPages prises  : %lu\n",
               m.pages_totales, m.pages_libres, m.pages_totales - m.pages_libres);
        return 0;
    }
    printf("%10s %10s\n", "libres", "prises");
    for (;;) {                                  /* jusqu'a interruption */
        printf("%10lu %10lu\n", m.pages_libres, m.pages_totales - m.pages_libres);
        if (fflush(stdout)) return 1;
        sleep(pause_);
        if (releve(&m)) return 1;
    }
}
