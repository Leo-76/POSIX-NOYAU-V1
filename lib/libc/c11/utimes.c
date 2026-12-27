int utimes(const char *p, const struct timeval t[2])
{
    struct timespec s[2];
    if (t) for (int i = 0; i < 2; i++) {
        if (t[i].tv_usec < 0 || t[i].tv_usec >= 1000000) { errno = EINVAL; return -1; }
        s[i] = (struct timespec){ t[i].tv_sec, t[i].tv_usec * 1000 };
    }
    return utimensat(AT_FDCWD, p, t ? s : NULL, 0);
}
