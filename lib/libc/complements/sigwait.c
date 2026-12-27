int sigwait(const sigset_t *s, int *sig)
{
    int avant = errno, n;
    while ((n = sigtimedwait(s, NULL, NULL)) < 0 && errno == EINTR) { }
    int e = n < 0 ? errno : 0;
    errno = avant;
    if (!e) *sig = n;
    return e;
}
