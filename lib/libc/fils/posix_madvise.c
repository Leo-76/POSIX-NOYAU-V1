int posix_madvise(void *a, size_t n, int conseil)
{
    int avant = errno, e = 0;
    if (conseil < POSIX_MADV_NORMAL || conseil > POSIX_MADV_DONTNEED) return EINVAL;
    if (n && msync(a, n, MS_ASYNC)) e = errno;
    errno = avant;
    return e;
}
