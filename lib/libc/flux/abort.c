void abort(void)
{
    sigset_t s; sigemptyset(&s); sigaddset(&s, SIGABRT); sigprocmask(SIG_UNBLOCK, &s, 0);
    raise(SIGABRT);
    signal(SIGABRT, SIG_DFL); raise(SIGABRT);
    _exit(127);
}
