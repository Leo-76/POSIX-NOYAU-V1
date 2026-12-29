/* procctl (<sys/procctl.h>) */
#include <sys/procctl.h>
int procctl(int genre, int id, int cmd, void *data)
{
    if (genre != P_PID) { errno = EINVAL; return -1; }
    return (int)S3(procctl, id, cmd, data);
}
