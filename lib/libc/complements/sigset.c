sighandler_t sigset(int s, sighandler_t h)
{
    sigset_t m, avant;
    struct sigaction a = { h, 0, 0, 0 }, o;
    if (un_masque(s, &m) || sigprocmask(SIG_BLOCK, NULL, &avant)) return SIG_ERR;
    if (sigaction(s, h == SIG_HOLD ? NULL : &a, &o)) return SIG_ERR;
    if (sigprocmask(h == SIG_HOLD ? SIG_BLOCK : SIG_UNBLOCK, &m, NULL)) return SIG_ERR;
    return sigismember(&avant, s) ? SIG_HOLD : o.sa_handler;
}
