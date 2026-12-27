static long msgsnd_(int id, u64 u, u64 n, int drapeaux)
{
    long type;
    if (n > MSGMAX) return -EINVAL;
    for (;;) {
        struct msgq *q = trouve(files, sizeof *files, id);
        if (!q) return -EINVAL;
        if (acces(&q->o.perm, 2)) return -EACCES;
        if (copyin(&type, u, sizeof type)) return -EFAULT;
        if (type < 1) return -EINVAL;
        if (q->d.msg_qnum < NMSG && q->octets + n <= q->d.msg_qbytes) {
            u8 *p = page_alloc();
            if (!p) return -ENOMEM;
            if (n && copyin(p, u + sizeof type, n)) { page_free(p); return -EFAULT; }
            q->m[q->d.msg_qnum++] = (struct message){ p, type, n };
            q->octets += n;
            q->d.msg_lspid = cur->pid; q->d.msg_stime = maintenant();
            reveiller(q);
            return 0;
        }
        if (drapeaux & IPC_NOWAIT) return -EAGAIN;
        moi->sem = id % NIPC + 1; moi->sem_num = -1; moi->sem_zero = 2;
        int coupe = dormir(q);
        moi->sem = 0;
        if (coupe) return -EINTR;
        if (!trouve(files, sizeof *files, id)) return -EIDRM;
    }
}
