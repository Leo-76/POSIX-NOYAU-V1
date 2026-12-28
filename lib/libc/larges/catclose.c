int catclose(nl_catd d)
{
    if (d == (nl_catd)-1) { errno = EBADF; return -1; }
    struct __catalogue *c = (struct __catalogue *)d;
    free(c->image);
    free(c);
    return 0;
}
