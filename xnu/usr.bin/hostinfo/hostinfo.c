/* hostinfo : la machine vue par les appels Mach de l'hote */
#include "libc.h"
#include <mach/mach_host.h>
#include <mach/clock.h>
#include <sys/sysctl.h>

int main(int ac, char **av)
{
    (void)av;
    if (ac != 1) { dprintf(2, "usage: hostinfo\n"); return 1; }
    struct host_basic_info b;
    struct host_load_info h;
    mach_msg_type_number_t n = HOST_BASIC_INFO_COUNT, m = HOST_LOAD_INFO_COUNT;
    if (host_info(mach_host_self(), HOST_BASIC_INFO, (host_info_t)&b, &n) != KERN_SUCCESS
        || host_statistics(mach_host_self(), HOST_LOAD_INFO, (host_info_t)&h, &m) != KERN_SUCCESS) {
        dprintf(2, "hostinfo: le noyau ne repond pas\n");
        return 1;
    }
    char texte[64];
    size_t taille = sizeof texte;
    printf("Processeurs disponibles : %u sur %u\n", b.avail_cpus, b.max_cpus);
    if (!sysctlbyname("machdep.cpu.brand_string", texte, &taille, 0, 0)) printf("Processeur : %s\n", texte);
    printf("Memoire : %llu Mo\n", b.memory_size >> 20);
    printf("En marche depuis : %lu s\n", mach_absolute_time() / NSEC_PER_SEC);
    printf("Charge moyenne : %u.%02u %u.%02u %u.%02u\n",
           h.avenrun[0] / LOAD_SCALE, h.avenrun[0] % LOAD_SCALE / 10, h.avenrun[1] / LOAD_SCALE,
           h.avenrun[1] % LOAD_SCALE / 10, h.avenrun[2] / LOAD_SCALE, h.avenrun[2] % LOAD_SCALE / 10);
    return fflush(stdout) != 0;
}
