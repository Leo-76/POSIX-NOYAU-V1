int posix_fadvise(int fd, off_t debut, off_t n, int conseil)
{
    struct stat s;
    if (fstat(fd, &s)) return EBADF;
    if (S_ISFIFO(s.st_mode)) return ESPIPE;
    return n < 0 || conseil < POSIX_FADV_NORMAL || conseil > POSIX_FADV_NOREUSE ? EINVAL : 0;
}
