/* Files de messages POSIX : une memoire partagee par file, dans /dev/mqueue */
#ifndef MQUEUE_H
#define MQUEUE_H
#include "libc.h"
typedef int mqd_t;
struct mq_attr { long mq_flags, mq_maxmsg, mq_msgsize, mq_curmsgs; };
#define MQ_PRIO_MAX 32768
#define MQ_OPEN_MAX 32
mqd_t mq_open(const char *, int, ...); int mq_close(mqd_t), mq_unlink(const char *);
int mq_send(mqd_t, const char *, size_t, unsigned), mq_timedsend(mqd_t, const char *, size_t, unsigned, const struct timespec *);
ssize_t mq_receive(mqd_t, char *, size_t, unsigned *), mq_timedreceive(mqd_t, char *, size_t, unsigned *, const struct timespec *);
int mq_getattr(mqd_t, struct mq_attr *), mq_setattr(mqd_t, const struct mq_attr *, struct mq_attr *);
int mq_notify(mqd_t, const struct sigevent *);
#endif
