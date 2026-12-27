pid_t fork(void)
{
    __crochets_fork(0);
    pid_t p = S0(fork);
    if (!p) { __verrous_apres_fork(); __fils_apres_fork(); if (__aio_apres_fork) __aio_apres_fork(); }
    __crochets_fork(p ? 1 : 2);
    return p;
}
