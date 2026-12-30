/* kqueue et kevent, a la maniere de BSD (sous-ensemble) */
#ifndef _SYS_EVENT_H
#define _SYS_EVENT_H

#define EVFILT_READ     (-1)
#define EVFILT_WRITE    (-2)
#define EVFILT_TIMER    (-7)
#define EVFILT_MACHPORT (-8)    /* ident : nom du port */
#define EVFILT_USER     (-11)

#define EV_ADD          0x0001
#define EV_DELETE       0x0002
#define EV_ENABLE       0x0004
#define EV_DISABLE      0x0008
#define EV_ONESHOT      0x0010
#define EV_CLEAR        0x0020
#define EV_ERROR        0x4000
#define EV_EOF          0x8000

#define NOTE_SECONDS    0x00000001u     /* EVFILT_TIMER : data en secondes */
#define NOTE_TRIGGER    0x01000000u     /* EVFILT_USER : declenche */
#define NOTE_FFLAGSMASK 0x00ffffffu

struct kevent {
    unsigned long ident;
    short filter;
    unsigned short flags;
    unsigned int fflags;
    long data;
    void *udata;
};

#define EV_SET(k, i, f, fl, ff, d, u) do { struct kevent *ev_ = (k); \
    ev_->ident = (i); ev_->filter = (f); ev_->flags = (fl); \
    ev_->fflags = (ff); ev_->data = (d); ev_->udata = (u); } while (0)

/* les arguments de kevent, passes au noyau par leur adresse */
struct kevent_appel {
    const struct kevent *changelist;
    int nchanges;
    struct kevent *eventlist;
    int nevents;
    const void *timeout;        /* struct timespec, ou NULL */
};

struct timespec;
int kqueue(void);
int kqueue1(int flags);
int kevent(int kq, const struct kevent *changelist, int nchanges,
           struct kevent *eventlist, int nevents, const struct timespec *timeout);
#endif
