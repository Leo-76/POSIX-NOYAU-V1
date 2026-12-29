#include <sys/event.h>
int kqueue1(int flags) { return S1(kqueue, flags); }
int kqueue(void) { return kqueue1(0); }
int kevent(int kq, const struct kevent *changelist, int nchanges,
           struct kevent *eventlist, int nevents, const struct timespec *timeout)
{
    struct kevent_appel a = { changelist, nchanges, eventlist, nevents, timeout };
    return S2(kevent, kq, &a);
}
