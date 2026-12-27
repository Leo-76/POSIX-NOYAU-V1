int mq_getattr(mqd_t q, struct mq_attr *a)
{
    struct file_msg *f = file_de(q);
    if (!f) return -1;
    *a = (struct mq_attr){ files[q].flags & O_NONBLOCK, f->maxmsg, f->msgsize, f->nb };
    return 0;
}
