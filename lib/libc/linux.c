/* appels nommes comme ceux de Linux (sys/gnu/linux) */
#include "libc.h"
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/file.h>
#include <sys/inotify.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/sem.h>
#include <sys/sendfile.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <sys/timerfd.h>
#include <sys/uio.h>
#include <sys/xattr.h>

/* un appel a cinq arguments ; -1 et errno en cas d'erreur */
static long appel(long n, long a, long b, long c, long d, long e)
{
    long r;
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8) : "memory", "rcx", "r11");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
#define A(n, a, b, c, d, e) appel(SYS_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e))

#include "linux/attente.c"
#include "linux/evenements.c"
#include "linux/memoire.c"
#include "linux/fichiers.c"
#include "linux/processus.c"
#include "linux/reseau.c"
#include "linux/systeme.c"
#include "linux/xattr.c"
