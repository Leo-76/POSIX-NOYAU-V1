/* Mach : horloges */
#include <mach/clock.h>
/* les appels Mach rendent un code KERN_ et ne touchent pas a errno */
static kern_return_t mach_code(long r, int avant)
{
    if (r >= 0) return (kern_return_t)r;
    errno = avant;
    return KERN_INVALID_ARGUMENT;
}
static kern_return_t horloge(int op, int id, unsigned long *ns)
{
    int avant = errno;
    return mach_code(S3(mach_clock, op, id, ns), avant);
}
static mach_timespec_t en_timespec(unsigned long ns) { return (mach_timespec_t){ (unsigned)(ns / NSEC_PER_SEC), (int)(ns % NSEC_PER_SEC) }; }
/* le service d'une horloge est son numero plus un : zero n'en designe aucun */
kern_return_t host_get_clock_service(host_t host, int clock_id, clock_serv_t *clock)
{
    if (host != 1 || !clock || (clock_id != SYSTEM_CLOCK && clock_id != CALENDAR_CLOCK)) return KERN_INVALID_ARGUMENT;
    *clock = clock_id + 1;
    return KERN_SUCCESS;
}
kern_return_t clock_get_time(clock_serv_t clock, mach_timespec_t *time)
{
    unsigned long ns;
    if (!time) return KERN_INVALID_ARGUMENT;
    kern_return_t r = horloge(MACH_CLOCK_LIT, clock - 1, &ns);
    if (r == KERN_SUCCESS) *time = en_timespec(ns);
    return r;
}
kern_return_t clock_sleep(clock_serv_t clock, sleep_type_t type, mach_timespec_t time, mach_timespec_t *wakeup)
{
    if (time.tv_nsec < 0 || time.tv_nsec >= (int)NSEC_PER_SEC || (type != TIME_ABSOLUTE && type != TIME_RELATIVE))
        return KERN_INVALID_ARGUMENT;
    unsigned long ns = time.tv_sec * NSEC_PER_SEC + time.tv_nsec, la = 0;
    kern_return_t r = KERN_SUCCESS;
    if (type == TIME_RELATIVE) {
        r = horloge(MACH_CLOCK_LIT, clock - 1, &la);
        ns += la;
    }
    if (r == KERN_SUCCESS) r = horloge(MACH_CLOCK_ATTEND, clock - 1, &ns);
    if (wakeup && (r == KERN_SUCCESS || r == KERN_ABORTED) && horloge(MACH_CLOCK_LIT, clock - 1, &la) == KERN_SUCCESS)
        *wakeup = en_timespec(la);
    return r;
}
unsigned long mach_absolute_time(void)
{
    unsigned long ns = 0;
    horloge(MACH_CLOCK_LIT, SYSTEM_CLOCK, &ns);
    return ns;
}
kern_return_t mach_timebase_info(mach_timebase_info_t info)
{
    if (!info) return KERN_INVALID_ARGUMENT;
    info->numer = info->denom = 1;
    return KERN_SUCCESS;
}
kern_return_t mach_wait_until(unsigned long deadline) { return horloge(MACH_CLOCK_ATTEND, SYSTEM_CLOCK, &deadline); }
