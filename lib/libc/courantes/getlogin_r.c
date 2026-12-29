int getlogin_r(char *d, size_t n)
{
    return syscall(SYS_getlogin, (long)d, (long)n, 0) ? errno : 0;
}
