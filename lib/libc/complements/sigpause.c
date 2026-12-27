int sigpause(int s)
{
    sigset_t m;
    if (sigprocmask(SIG_BLOCK, NULL, &m) || sigdelset(&m, s)) return -1;
    return sigsuspend(&m);
}
