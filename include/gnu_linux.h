/* Appels nommes comme ceux de Linux (sys/gnu/linux) : constantes et structures
   partagees entre le noyau et les programmes. Non compatible binaire. */
#ifndef GNU_LINUX_H
#define GNU_LINUX_H
#include "abi.h"

/* evenements.c : eventfd, timerfd, signalfd, inotify */
#define EFD_SEMAPHORE 1
#define EFD_NONBLOCK O_NONBLOCK
#define EFD_CLOEXEC O_CLOEXEC
typedef unsigned long eventfd_t;
#define TFD_NONBLOCK O_NONBLOCK
#define TFD_CLOEXEC O_CLOEXEC
#define TFD_TIMER_ABSTIME 1
#define SFD_NONBLOCK O_NONBLOCK
#define SFD_CLOEXEC O_CLOEXEC
struct signalfd_siginfo {
    unsigned int ssi_signo; int ssi_code; unsigned int ssi_pid, ssi_uid; int ssi_status, ssi_int;
    unsigned long ssi_ptr; unsigned char ssi_reste[96];
};
#define IN_MODIFY 0x002
#define IN_CREATE 0x100
#define IN_DELETE 0x200
#define IN_DELETE_SELF 0x400
#define IN_Q_OVERFLOW 0x4000
#define IN_IGNORED 0x8000
#define IN_ISDIR 0x40000000
#define IN_ALL_EVENTS (IN_MODIFY | IN_CREATE | IN_DELETE | IN_DELETE_SELF)
#define IN_NONBLOCK O_NONBLOCK
#define IN_CLOEXEC O_CLOEXEC
struct inotify_event { int wd; unsigned int mask, cookie, len; char name[]; };

/* attente.c : epoll */
#define EPOLLIN 0x001
#define EPOLLOUT 0x004
#define EPOLLERR 0x008
#define EPOLLHUP 0x010
#define EPOLLONESHOT (1u << 30)
#define EPOLL_CTL_ADD 1
#define EPOLL_CTL_DEL 2
#define EPOLL_CTL_MOD 3
#define EPOLL_CLOEXEC O_CLOEXEC
typedef union epoll_data { void *ptr; int fd; unsigned int u32; unsigned long u64; } epoll_data_t;
struct epoll_event { unsigned int events; epoll_data_t data; };

/* memoire.c */
#define MFD_CLOEXEC 1
#define MREMAP_MAYMOVE 1
#define MADV_NORMAL 0
#define MADV_DONTNEED 4

/* fichiers.c */
#define LOCK_SH 1
#define LOCK_EX 2
#define LOCK_NB 4
#define LOCK_UN 8
#define CLOSE_RANGE_CLOEXEC 4

/* processus.c */
#define PR_SET_PDEATHSIG 1
#define PR_GET_PDEATHSIG 2
#define PR_SET_NAME 15
#define PR_GET_NAME 16

/* reseau.c */
#define MSG_WAITFORONE 0x10000

/* systeme.c */
struct sysinfo {
    long uptime; unsigned long loads[3];    /* loads : multiplies par 65536 */
    unsigned long totalram, freeram, sharedram, bufferram, totalswap, freeswap;
    unsigned short procs; unsigned long totalhigh, freehigh; unsigned int mem_unit;
};

/* xattr.c : attributs « user. » des fichiers en memoire */
#define XATTR_CREATE 1
#define XATTR_REPLACE 2
#define XATTR_NAME_MAX 63
#define XATTR_SIZE_MAX 256
#define XATTR_PAR_CHEMIN 0
#define XATTR_PAR_LIEN 1
#define XATTR_PAR_FD 2
#endif
