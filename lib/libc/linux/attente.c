int epoll_create1(int f) { return (int)A(epoll_create, f, 0, 0, 0, 0); }
int epoll_create(int taille) { if (taille <= 0) { errno = EINVAL; return -1; } return epoll_create1(0); }
int epoll_ctl(int e, int op, int fd, struct epoll_event *ev) { return (int)A(epoll_ctl, e, op, fd, ev, 0); }
int epoll_wait(int e, struct epoll_event *ev, int max, int ms) { return (int)A(epoll_wait, e, ev, max, ms, 0); }
/* le masque est pose puis rendu par la libc : pas d'un seul coup comme sous Linux */
int epoll_pwait(int e, struct epoll_event *ev, int max, int ms, const sigset_t *masque)
{
    sigset_t avant;
    if (masque) sigprocmask(SIG_SETMASK, masque, &avant);
    int r = epoll_wait(e, ev, max, ms), err = errno;
    if (masque) sigprocmask(SIG_SETMASK, &avant, NULL);
    errno = err;
    return r;
}
