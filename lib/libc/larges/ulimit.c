/* ---------- ulimit : la limite de taille de fichier, en blocs de 512 octets ---------- */
long ulimit(int cmd, ...)
{
    struct rlimit l;
    if (cmd == UL_GETFSIZE) return getrlimit(RLIMIT_FSIZE, &l) ? -1 : (long)(l.rlim_cur / 512);
    if (cmd != UL_SETFSIZE) { errno = EINVAL; return -1; }
    va_list a; va_start(a, cmd); long v = va_arg(a, long); va_end(a);
    l.rlim_cur = l.rlim_max = (rlim_t)v * 512;
    return setrlimit(RLIMIT_FSIZE, &l) ? -1 : v;
}
