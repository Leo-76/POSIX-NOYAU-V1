#ifndef SYS_SOCKET_H
#define SYS_SOCKET_H
#include "../libc.h"
#include "uio.h"
int socket(int, int, int), socketpair(int, int, int, int [2]), bind(int, const struct sockaddr *, socklen_t), listen(int, int);
int accept(int, struct sockaddr *, socklen_t *), accept4(int, struct sockaddr *, socklen_t *, int), connect(int, const struct sockaddr *, socklen_t);
ssize_t send(int, const void *, size_t, int), recv(int, void *, size_t, int);
ssize_t sendto(int, const void *, size_t, int, const struct sockaddr *, socklen_t), recvfrom(int, void *, size_t, int, struct sockaddr *, socklen_t *);
ssize_t sendmsg(int, const struct msghdr *, int), recvmsg(int, struct msghdr *, int);
/* sys/gnu/linux ; recvmmsg : le delai doit etre nul */
#include "../gnu_linux.h"
struct mmsghdr { struct msghdr msg_hdr; unsigned int msg_len; };
int sendmmsg(int, struct mmsghdr *, unsigned int, int), recvmmsg(int, struct mmsghdr *, unsigned int, int, struct timespec *);
int shutdown(int, int), sockatmark(int);
int getsockname(int, struct sockaddr *, socklen_t *), getpeername(int, struct sockaddr *, socklen_t *);
int setsockopt(int, int, int, const void *, socklen_t), getsockopt(int, int, int, void *, socklen_t *);
#define __CMSG_ALIGNE(n) (((n) + sizeof(long) - 1) & ~(sizeof(long) - 1))
#define CMSG_DATA(c) ((unsigned char *)((struct cmsghdr *)(c) + 1))
#define CMSG_ALIGN(n) __CMSG_ALIGNE(n)
#define CMSG_LEN(n) (sizeof(struct cmsghdr) + (n))
#define CMSG_SPACE(n) (sizeof(struct cmsghdr) + __CMSG_ALIGNE(n))
#define CMSG_FIRSTHDR(m) ((m)->msg_controllen >= sizeof(struct cmsghdr) ? (struct cmsghdr *)(m)->msg_control : (struct cmsghdr *)0)
#define CMSG_NXTHDR(m, c) ((char *)(c) + __CMSG_ALIGNE((c)->cmsg_len) + sizeof(struct cmsghdr) > (char *)(m)->msg_control + (m)->msg_controllen \
    ? (struct cmsghdr *)0 : (struct cmsghdr *)((char *)(c) + __CMSG_ALIGNE((c)->cmsg_len)))
#endif
