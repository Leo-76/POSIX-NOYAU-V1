int sendmmsg(int s, struct mmsghdr *v, unsigned int n, int f) { return (int)A(sendmmsg, s, v, n, f, 0); }
int recvmmsg(int s, struct mmsghdr *v, unsigned int n, int f, struct timespec *delai)
{
    if (delai) { errno = EINVAL; return -1; }
    return (int)A(recvmmsg, s, v, n, f, 0);
}
