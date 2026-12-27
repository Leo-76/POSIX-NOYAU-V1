static long msgrcv_(int id, u64 u, u64 n, long voulu, int drapeaux)
{
    if ((long)n < 0) return -EINVAL;
    for (;;) {
        struct msgq *q = trouve(files, sizeof *files, id);
        if (!q) return -EINVAL;
        if (acces(&q->o.perm, 4)) return -EACCES;
        int k = -1;
        for (int i = 0; i < (int)q->d.msg_qnum; i++) {
            long t = q->m[i].type;
            if (voulu >= 0) { if (!voulu || t == voulu) { k = i; break; } }
            else if ((u64)t <= -(u64)voulu && (k < 0 || t < q->m[k].type)) k = i;
        }
        if (k >= 0) {
            u64 l = q->m[k].taille;
            if (l > n) { if (!(drapeaux & MSG_NOERROR)) return -E2BIG; l = n; }
            if (copyout(u, &q->m[k].type, sizeof(long)) || (l && copyout(u + sizeof(long), q->m[k].page, l))) return -EFAULT;
            file_retire(q, k);
            q->d.msg_lrpid = cur->pid; q->d.msg_rtime = maintenant();
            reveiller(q);
            return (long)l;
        }
        if (drapeaux & IPC_NOWAIT) return -ENOMSG;
        moi->sem = id % NIPC + 1; moi->sem_num = -1; moi->sem_zero = 3;
        int coupe = dormir(q);
        moi->sem = 0;
        if (coupe) return -EINTR;
        if (!trouve(files, sizeof *files, id)) return -EIDRM;
    }
}
