int mq_setattr(mqd_t q, const struct mq_attr *a, struct mq_attr *avant)
{
    if (avant && mq_getattr(q, avant)) return -1;
    if (!file_de(q)) return -1;
    files[q].flags = (files[q].flags & ~O_NONBLOCK) | (a->mq_flags & O_NONBLOCK);
    return 0;
}
