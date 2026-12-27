int posix_fallocate(int fd, off_t debut, off_t n)
{
    struct stat s; int avant = errno, e = 0, f = fcntl(fd, F_GETFL, 0);
    if (debut < 0 || n <= 0) e = EINVAL;
    else if (f < 0 || (f & O_ACCMODE) == O_RDONLY || fstat(fd, &s)) e = EBADF;
    else if (S_ISFIFO(s.st_mode)) e = ESPIPE;
    else if (!S_ISREG(s.st_mode)) e = ENODEV;
    else if (debut > 0x7fffffffffffL - n) e = EFBIG;
    else if (debut + n > s.st_size && ftruncate(fd, debut + n)) e = errno;
    errno = avant;
    return e;
}
