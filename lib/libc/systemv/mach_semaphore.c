/* Mach : semaphores et inventaire des objets */
#include <mach/port_info.h>
static kern_return_t sema(struct semaphore_appel *a)
{
    int avant = errno;
    return mach_code(S1(semaphore, a), avant);
}
static kern_return_t sema_simple(int op, semaphore_t nom, semaphore_t autre, unsigned long delai)
{
    struct semaphore_appel a = { op, 0, nom, autre, delai, 0 };
    return sema(&a);
}
kern_return_t semaphore_create(mach_port_t task, semaphore_t *semaphore, int policy, int value)
{
    if (task != 1 || !semaphore || policy != SYNC_POLICY_FIFO) return KERN_INVALID_ARGUMENT;
    struct semaphore_appel a = { SEMA_CREE, value, 0, 0, 0, semaphore };
    return sema(&a);
}
kern_return_t semaphore_destroy(mach_port_t task, semaphore_t semaphore)
{
    return task == 1 ? sema_simple(SEMA_DETRUIT, semaphore, 0, 0) : KERN_INVALID_ARGUMENT;
}
kern_return_t semaphore_signal(semaphore_t s) { return sema_simple(SEMA_SIGNALE, s, 0, 0); }
kern_return_t semaphore_signal_all(semaphore_t s) { return sema_simple(SEMA_SIGNALE_TOUS, s, 0, 0); }
kern_return_t semaphore_wait(semaphore_t s) { return sema_simple(SEMA_ATTEND, s, 0, SEMA_SANS_DELAI); }
kern_return_t semaphore_wait_signal(semaphore_t wait, semaphore_t signal)
{
    return signal ? sema_simple(SEMA_ATTEND, wait, signal, SEMA_SANS_DELAI) : KERN_INVALID_ARGUMENT;
}
kern_return_t semaphore_timedwait(semaphore_t s, mach_timespec_t t)
{
    if (t.tv_nsec < 0 || t.tv_nsec >= (int)NSEC_PER_SEC) return KERN_INVALID_ARGUMENT;
    return sema_simple(SEMA_ATTEND, s, 0, t.tv_sec * NSEC_PER_SEC + t.tv_nsec);
}
kern_return_t mach_port_space_next(int *index, struct mach_objet *objet)
{
    int avant = errno;
    return mach_code(S2(mach_objet, index, objet), avant);
}
