static int maitre(int fd, int *n)
{
    if (!S3(ioctl, fd, TIOCGPTN, n)) return 0;
    if (errno == ENOTTY) errno = EINVAL;
    return -1;
}
/* le noyau donne deja l'esclave a l'utilisateur qui ouvre le maitre (mode 620) */
int grantpt(int fd) { int n; return maitre(fd, &n); }
