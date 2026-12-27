static long shmat_(int id, u64 adr, int drapeaux)
{
    struct segment *s = trouve(segments, sizeof *segments, id);
    if (!s) return -EINVAL;
    int lecture = drapeaux & SHM_RDONLY;
    if (acces(&s->o.perm, lecture ? 4 : 6)) return -EACCES;
    if (adr % PAGE) { if (!(drapeaux & SHM_RND)) return -EINVAL; adr &= ~(PAGE - 1); }
    long r = mmap_segment(s->ip, adr, lecture ? PROT_READ : PROT_READ | PROT_WRITE);
    if (r > 0) s->d.shm_atime = maintenant(), s->d.shm_lpid = cur->pid;
    return r;
}

long ipc_appel(struct cadre *c)
{
    u64 a = c->rdi, b = c->rsi, d = c->rdx, e = c->r10;
    int cree; long r;
    switch (c->rax) {
    case SYS_msgget:
        if ((r = obtient(files, sizeof *files, (key_t)a, (int)b, &cree)) >= 0 && cree) {
            struct msgq *q = &files[r % NIPC];
            memset(&q->d, 0, sizeof q->d); q->octets = 0;
            q->d.msg_qbytes = MSGMNB; q->d.msg_ctime = maintenant();
            q->o.pris = 1;
        }
        return r;
    case SYS_msgsnd: return msgsnd_((int)a, b, d, (int)e);
    case SYS_msgrcv: return msgrcv_((int)a, b, d, (long)e, (int)c->r8);
    case SYS_msgctl: return msgctl_((int)a, (int)b, d);
    case SYS_semget:
        if ((int)b < 0 || b > NSEMS) return -EINVAL;
        if ((r = obtient(ensembles, sizeof *ensembles, (key_t)a, (int)d, &cree)) < 0) return r;
        if (cree) {
            struct ensemble *s = &ensembles[r % NIPC];
            if (!b) return -EINVAL;
            memset(&s->d, 0, sizeof s->d); memset(s->val, 0, sizeof s->val); memset(s->pid, 0, sizeof s->pid);
            s->d.sem_nsems = b; s->d.sem_ctime = maintenant();
            s->o.pris = 1;
        } else if (b > ensembles[r % NIPC].d.sem_nsems) return -EINVAL;
        return r;
    case SYS_semop: return semop_((int)a, b, d);
    case SYS_semctl: return semctl_((int)a, (int)b, (int)d, e);
    case SYS_shmget:
        if ((r = obtient(segments, sizeof *segments, (key_t)a, (int)d, &cree)) < 0) return r;
        if (cree) {
            struct segment *s = &segments[r % NIPC];
            if (!b || b > SHMMAX) return -EINVAL;
            struct inode *ip = ialloc(S_IFREG | 0600, 0);
            if (!ip) return -ENOSPC;
            ip->size = b;
            s->ip = iget(ip);
            memset(&s->d, 0, sizeof s->d);
            s->d.shm_segsz = b; s->d.shm_cpid = cur->pid; s->d.shm_ctime = maintenant();
            s->o.pris = 1;
        } else if (b > segments[r % NIPC].d.shm_segsz) return -EINVAL;
        return r;
    case SYS_shmat: return shmat_((int)a, b, (int)d);
    case SYS_shmctl: return shmctl_((int)a, (int)b, d);
    case SYS_shmdt: {
        struct inode *ip = NULL;
        long e_ = mmap_detache(a, &ip);
        struct segment *s = e_ ? NULL : segment_de(ip);
        if (s) s->d.shm_dtime = maintenant(), s->d.shm_lpid = cur->pid;
        return e_;
    }
    }
    return -ENOSYS;
}
