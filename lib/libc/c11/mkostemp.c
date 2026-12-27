int mkostemp(char *m, int drapeaux)
{
    if (drapeaux & ~(O_APPEND | O_CLOEXEC | O_SYNC | O_DSYNC)) { errno = EINVAL; return -1; }
    int f = mkstemp(m);
    if (f < 0) return f;
    if (drapeaux & O_CLOEXEC) fcntl(f, F_SETFD, FD_CLOEXEC);
    if (drapeaux & ~O_CLOEXEC) fcntl(f, F_SETFL, fcntl(f, F_GETFL) | (drapeaux & ~O_CLOEXEC));
    return f;
}
