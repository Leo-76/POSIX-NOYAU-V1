/* close_range et closefrom, a la maniere de BSD : agir sur une plage de descripteurs */
#include "k.h"
#include "sys/unistd.h"

long sys_close_range(u64 bas, u64 haut, int drapeaux)
{
    if ((drapeaux & ~CLOSE_RANGE_CLOEXEC) || bas > haut) return -EINVAL;
    for (u64 i = bas; i < OPEN_MAX && i <= haut; i++) {
        if (!cur->fd[i]) continue;
        if (drapeaux & CLOSE_RANGE_CLOEXEC) cur->cloexec |= 1u << i;
        else sys_close((int)i);
    }
    return 0;
}
