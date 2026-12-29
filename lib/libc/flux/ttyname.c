char *ttyname(int fd)
{
    static char pts[] = "/dev/pts/0";
    struct stat s;
    if (!isatty(fd) || fstat(fd, &s)) return NULL;
    if (s.st_rdev >= 16 && s.st_rdev < 24) { pts[9] = (char)('0' + s.st_rdev - 16); return pts; }
    return s.st_rdev == 1 ? "/dev/console" : "/dev/tty";
}
