/* portwait [-e] [-t secondes] nom : attend a la fois une ligne sur l'entree et un message sur le port
   Mach inscrit sous ce nom ; dit lequel est arrive. Attend par kqueue, ou par epoll avec -e. */
#include "../port.h"
#include <sys/event.h>
#include <sys/epoll.h>

static int usage(void) { dprintf(2, "usage: portwait [-e] [-t secondes] nom\n"); return 2; }

static int recoit(mach_port_t port)
{
    struct mot m;
    memset(&m, 0, sizeof m);
    if (mach_msg(&m.h, MACH_RCV_MSG | MACH_RCV_TIMEOUT, 0, sizeof m, port, 0, MACH_PORT_NULL) != MACH_MSG_SUCCESS) {
        dprintf(2, "portwait: reception impossible\n");
        return 1;
    }
    m.texte[sizeof m.texte - 1] = 0;
    printf("message : %s\n", m.texte);
    return 0;
}
static int clavier(void)
{
    char t[256];
    ssize_t n = read(0, t, sizeof t - 1);
    if (n < 0) { perror("portwait"); return 1; }
    t[n] = 0;
    if (n && t[n - 1] == '\n') t[n - 1] = 0;
    printf(n ? "entree : %s\n" : "entree : fin%s\n", n ? t : "");
    return 0;
}
/* rend 1 : le port, 0 : l'entree, -1 : rien avant le delai */
static int par_kqueue(mach_port_t port, int delai)
{
    struct kevent veut[2], e;
    EV_SET(&veut[0], port, EVFILT_MACHPORT, EV_ADD, 0, 0, 0);
    EV_SET(&veut[1], 0, EVFILT_READ, EV_ADD, 0, 0, 0);
    struct timespec t = { delai, 0 };
    int q = kqueue();
    int n = q < 0 ? -1 : kevent(q, veut, 2, &e, 1, delai < 0 ? NULL : &t);
    if (n < 0) { perror("portwait: kqueue"); exit(1); }
    return !n ? -1 : e.filter == EVFILT_MACHPORT;
}
static int par_epoll(mach_port_t port, int delai)
{
    struct epoll_event veut = { 0 }, e;
    int fd = mach_port_fd(port), ep = epoll_create1(0);
    veut.events = EPOLLIN; veut.data.fd = fd;
    if (fd < 0 || ep < 0 || epoll_ctl(ep, EPOLL_CTL_ADD, fd, &veut)) { perror("portwait: epoll"); exit(1); }
    veut.data.fd = 0;
    if (epoll_ctl(ep, EPOLL_CTL_ADD, 0, &veut)) { perror("portwait: epoll"); exit(1); }
    int n = epoll_wait(ep, &e, 1, delai < 0 ? -1 : delai * 1000);
    if (n < 0) { perror("portwait: epoll"); exit(1); }
    return !n ? -1 : e.data.fd == fd;
}
int main(int ac, char **av)
{
    int epoll = 0, delai = -1, i = 1;
    for (; i < ac && av[i][0] == '-'; i++) {
        if (!strcmp(av[i], "-e")) epoll = 1;
        else if (!strcmp(av[i], "-t") && i + 1 < ac) delai = atoi(av[++i]);
        else return usage();
    }
    if (ac - i != 1) return usage();
    mach_port_t port;
    if (mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &port) != KERN_SUCCESS
        || bootstrap_register(mach_task_self(), av[i], port) != KERN_SUCCESS) {
        dprintf(2, "portwait: %s : port impossible ou nom deja pris\n", av[i]);
        return 1;
    }
    int quoi = epoll ? par_epoll(port, delai) : par_kqueue(port, delai);
    if (quoi < 0) { puts("rien"); return 1; }
    return quoi ? recoit(port) : clavier();
}
