/* portsend nom texte : envoie un message Mach au port inscrit sous ce nom (voir portwait) */
#include "../port.h"

int main(int ac, char **av)
{
    if (ac != 3) { dprintf(2, "usage: portsend nom texte\n"); return 2; }
    mach_port_t port;
    if (bootstrap_look_up(mach_task_self(), av[1], &port) != KERN_SUCCESS) {
        dprintf(2, "portsend: %s : aucun port de ce nom\n", av[1]);
        return 1;
    }
    struct mot m;
    memset(&m, 0, sizeof m);
    strlcpy(m.texte, av[2], sizeof m.texte);
    m.h.msgh_remote_port = port;
    if (mach_msg(&m.h, MACH_SEND_MSG | MACH_SEND_TIMEOUT, sizeof m, 0, MACH_PORT_NULL, 2000, MACH_PORT_NULL) != MACH_MSG_SUCCESS) {
        dprintf(2, "portsend: envoi impossible\n");
        return 1;
    }
    return 0;
}
