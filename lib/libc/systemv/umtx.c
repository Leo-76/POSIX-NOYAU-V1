/* _umtx_op (<sys/umtx.h>) */
#include <sys/umtx.h>
int _umtx_op(void *obj, int op, unsigned long val, void *uaddr, void *uaddr2)
{
    struct umtx_appel a = { obj, op, val, uaddr2 };
    (void)uaddr;
    return (int)S1(umtx_op, &a);
}
