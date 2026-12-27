int lockf(int fd, int quoi, off_t taille)
{
    struct flock v = { .l_type = F_WRLCK, .l_whence = SEEK_CUR, .l_start = 0, .l_len = taille };
    if (quoi == F_LOCK) return fcntl(fd, F_SETLKW, &v);
    if (quoi == F_TLOCK) return fcntl(fd, F_SETLK, &v);
    if (quoi == F_ULOCK) { v.l_type = F_UNLCK; return fcntl(fd, F_SETLK, &v); }
    if (quoi != F_TEST) { errno = EINVAL; return -1; }
    if (fcntl(fd, F_GETLK, &v)) return -1;
    if (v.l_type == F_UNLCK || v.l_pid == getpid()) return 0;
    errno = EACCES;
    return -1;
}
