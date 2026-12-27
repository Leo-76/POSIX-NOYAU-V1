static struct file_msg *file_de(mqd_t q) { if (q < 0 || q >= MQ_OPEN_MAX || !files[q].f) { errno = EBADF; return NULL; } return files[q].f; }
int mq_close(mqd_t q)
{
    struct file_msg *f = file_de(q);
    if (!f) return -1;
    if (f->notif_pid == getpid()) f->notif_pid = 0, f->notif_seq++;
    munmap(f, files[q].taille);
    files[q].f = NULL;
    return 0;
}
