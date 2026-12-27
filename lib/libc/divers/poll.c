#define EN_ERREUR(e) do { errno = (e); return -1; } while (0)

int poll(struct pollfd *v, nfds_t n, int ms)
{
    __point_annulation();
    return syscall(SYS_poll, (long)v, (long)n, ms);
}
