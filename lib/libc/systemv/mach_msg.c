/* Mach : ports et messages */
#include <mach/message.h>
/* rend le nom ou zero ; kr recoit le code de retour, errno ne change pas */
static long demande_port(int op, mach_port_t nom, const char *texte, kern_return_t *kr)
{
    int avant = errno;
    long r = S3(mach_port, op, nom, texte);
    *kr = r < 0 ? errno : KERN_SUCCESS;
    errno = avant;
    return r < 0 ? 0 : r;
}
mach_port_t mach_task_self(void) { return 1; }
int mach_port_fd(mach_port_t port) { return (int)S3(port_fd, port, 0, 0); }
kern_return_t mach_port_allocate(mach_port_t task, int right, mach_port_name_t *name)
{
    kern_return_t kr;
    if (task != 1 || right != MACH_PORT_RIGHT_RECEIVE || !name) return KERN_INVALID_ARGUMENT;
    *name = demande_port(MACH_OP_ALLOUE, 0, 0, &kr);
    return kr;
}
mach_port_t mach_reply_port(void)
{
    mach_port_t n;
    return mach_port_allocate(1, MACH_PORT_RIGHT_RECEIVE, &n) == KERN_SUCCESS ? n : MACH_PORT_NULL;
}
kern_return_t mach_port_destroy(mach_port_t task, mach_port_name_t name)
{
    kern_return_t kr;
    if (task != 1) return KERN_INVALID_ARGUMENT;
    demande_port(MACH_OP_DETRUIT, name, 0, &kr);
    return kr;
}
/* le droit d'envoi n'est pas compte ici : seul le detenteur peut rendre le port */
kern_return_t mach_port_deallocate(mach_port_t task, mach_port_name_t name)
{
    return mach_port_destroy(task, name);
}
mach_msg_return_t mach_msg(mach_msg_header_t *msg, mach_msg_option_t option, unsigned int send_size,
                           unsigned int rcv_size, mach_port_name_t rcv_name, mach_msg_timeout_t timeout,
                           mach_port_name_t notify)
{
    struct mach_msg_appel a = { msg, option, send_size, rcv_size, rcv_name, timeout };
    (void)notify;
    return (mach_msg_return_t)S1(mach_msg, &a);
}
kern_return_t bootstrap_register(mach_port_t task, const char *name, mach_port_t port)
{
    kern_return_t kr;
    if (task != 1 || !name) return KERN_INVALID_ARGUMENT;
    demande_port(MACH_OP_INSCRIT, port, name, &kr);
    return kr;
}
kern_return_t bootstrap_look_up(mach_port_t task, const char *name, mach_port_t *port)
{
    kern_return_t kr;
    if (task != 1 || !name || !port) return KERN_INVALID_ARGUMENT;
    *port = demande_port(MACH_OP_CHERCHE, 0, name, &kr);
    return kr;
}
