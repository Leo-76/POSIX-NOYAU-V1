long sock_lit(struct file *f, u64 buf, u64 n)
{
    struct iovec v = { (void *)buf, n };
    struct msghdr m = { .msg_iov = &v, .msg_iovlen = 1 };
    char adr[ADRMAX]; int na;
    return recoit(f, f->sock, &m, 0, adr, &na);
}
