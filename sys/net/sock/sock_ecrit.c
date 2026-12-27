long sock_ecrit(struct file *f, u64 buf, u64 n)
{
    struct iovec v = { (void *)buf, n };
    struct msghdr m = { .msg_iov = &v, .msg_iovlen = 1 };
    return emet(f, f->sock, &m, NULL, 0, 0);
}
