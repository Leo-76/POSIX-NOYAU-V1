/* Un port Mach attendu comme un fichier : un descripteur, lisible quand un message attend, que poll, select,
   kevent et epoll savent surveiller ; et le filtre EVFILT_MACHPORT de kqueue, qui prend le nom du port.
   On recoit ensuite le message par mach_msg. */
#include "../gnu/linux/linux.h"
#include "../xnu/osfmk/ipc/ipc_port.h"

/* messages en attente ; -1 : le port n'existe plus ou n'est pas a ce processus */
int port_attente(mach_port_t nom)
{
    struct ipc_port *p = ipc_port_trouve(nom);
    return p && p->pid == cur->pid ? (int)(p->ecrits - p->lus) : -1;
}
/* pour poll et epoll, qui peuvent venir d'un fils : un port mort est « lisible », pour qu'on le sache */
int port_pret(mach_port_t nom)
{
    struct ipc_port *p = ipc_port_trouve(nom);
    return !p || p->ecrits != p->lus;
}
long sys_port_fd(mach_port_t nom, int drapeaux)
{
    if (port_attente(nom) < 0) return -EINVAL;
    struct gnufd *g;
    long fd = gl_nouveau(GL_MACHPORT, drapeaux, &g);
    if (fd >= 0) g->u.port = nom;
    return fd;
}
