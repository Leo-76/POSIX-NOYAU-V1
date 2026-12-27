sighandler_t signal(int s, sighandler_t h)
{
    struct sigaction a = { h, SA_RESTART, 0, 0 }, o;
    return sigaction(s, &a, &o) ? SIG_ERR : o.sa_handler;
}
