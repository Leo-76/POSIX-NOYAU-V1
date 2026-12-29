/* Mach : gsync et releve du compteur de programme */
#include <mach/gsync.h>
#include <mach/pc_sample.h>
static kern_return_t gsync_demande(mach_port_t task, struct gsync_appel *a)
{
    if (task != 1) return KERN_INVALID_ARGUMENT;
    int avant = errno;
    long r = S1(gsync, a);
    if (r < 0) { errno = avant; return KERN_INVALID_ADDRESS; }
    return (kern_return_t)r;
}
kern_return_t gsync_wait(mach_port_t task, unsigned int *addr, unsigned int val1, unsigned int val2,
                         unsigned int msec, int flags)
{
    struct gsync_appel a = { GSYNC_OP_ATTEND, flags, addr, 0, val1, val2, msec };
    return gsync_demande(task, &a);
}
kern_return_t gsync_wake(mach_port_t task, unsigned int *addr, unsigned int val, int flags)
{
    struct gsync_appel a = { GSYNC_OP_REVEIL, flags, addr, 0, val, 0, 0 };
    return gsync_demande(task, &a);
}
kern_return_t gsync_requeue(mach_port_t task, unsigned int *src, unsigned int *dst, int wake_one, int flags)
{
    struct gsync_appel a = { GSYNC_OP_DEPLACE, flags, src, dst, wake_one != 0, 0, 0 };
    return gsync_demande(task, &a);
}
static kern_return_t pc_demande(struct pc_appel *a)
{
    int avant = errno;
    long r = S1(pc_sample, a);
    if (r < 0) { errno = avant; return KERN_INVALID_ARGUMENT; }
    return (kern_return_t)r;
}
kern_return_t task_enable_pc_sampling(int pid, unsigned int *tick_usec)
{
    struct pc_appel a = { PC_OP_DEBUT, pid, tick_usec, 0, 0, 0 };
    return pc_demande(&a);
}
kern_return_t task_disable_pc_sampling(int pid)
{
    struct pc_appel a = { PC_OP_FIN, pid, 0, 0, 0, 0 };
    return pc_demande(&a);
}
kern_return_t task_get_sampled_pcs(int pid, unsigned int *seqno, struct sampled_pc *pcs, unsigned int *count)
{
    struct pc_appel a = { PC_OP_LIT, pid, 0, seqno, count, pcs };
    return pc_demande(&a);
}
