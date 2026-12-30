/* Prises : AF_UNIX et boucle locale AF_INET (127.0.0.0/8) et AF_INET6 (::1).
 * les octets passent d'une file de reception a l'autre dans le noyau.
 * Les adresses exterieures passent par la pile de sys/netinet, une fois l'interface configuree. */
#include "k.h"
#include "../netinet/netinet.h"
#include "sock/sock_ferme.c"
#include "sock/connecte.c"
#include "sock/emet.c"
#include "sock/recoit.c"
#include "sock/sock_lit.c"
#include "sock/sock_ecrit.c"
#include "sock/sock_poll.c"
#include "sock/option_pose.c"
#include "sock/option_lit.c"
#include "sock/sur_prise.c"
#include "sock/sock_appel.c"
#include "../hybride/route.c"
#include "../netinet/ip.c"
#include "../netinet/udp.c"
#include "../netinet/tcp.c"
#include "sock/sock_ioctl.c"

u32 nb_prises(unsigned long *max)
{
    u32 n = 0;
    for (int i = 0; i < NSOCK; i++) n += socks[i].utilise;
    *max = NSOCK;
    return n;
}
