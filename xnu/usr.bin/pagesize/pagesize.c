/* pagesize : la taille d'une page, en octets */
#include "libc.h"
#include <mach/vm.h>

int main(int ac, char **av)
{
    (void)av;
    vm_size_t page;
    if (ac != 1) { dprintf(2, "usage: pagesize\n"); return 1; }
    if (host_page_size(mach_host_self(), &page) != KERN_SUCCESS) return 1;
    printf("%lu\n", page);
    return fflush(stdout) != 0;
}
