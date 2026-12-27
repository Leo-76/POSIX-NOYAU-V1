int sigprocmask(int h, const sigset_t *a, sigset_t *o)
{
    sigset_t m;
    if (a) m = *a & ~(1UL << 32), a = &m;       /* le signal 33 sert a pthread_cancel */
    return S3(sigprocmask, h, a, o);
}
