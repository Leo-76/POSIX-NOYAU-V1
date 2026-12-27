static long shmctl_(int id, int cmd, u64 u)
{
    struct segment *s;
    if (cmd == IPC_STAT_INDEX) {
        if (id < 0 || id >= NIPC) return -EINVAL;
        s = &segments[id];
        if (!s->o.pris) return -ENOENT;
    } else if (!(s = trouve(segments, sizeof *segments, id))) return -EINVAL;
    switch (cmd) {
    case IPC_STAT: case IPC_STAT_INDEX:
        if (cmd == IPC_STAT && acces(&s->o.perm, 4)) return -EACCES;
        s->d.shm_perm = s->o.perm; s->d.shm_nattch = attaches(s->ip);
        if (copyout(u, &s->d, sizeof s->d)) return -EFAULT;
        return cmd == IPC_STAT ? 0 : ident(&s->o.perm, id);
    case IPC_SET: {
        struct shmid_ds d;
        if (maitre(&s->o.perm)) return -EPERM;
        if (copyin(&d, u, sizeof d)) return -EFAULT;
        if (change_perm(&s->o.perm, &d.shm_perm)) return -EINVAL;
        s->d.shm_ctime = maintenant();
        return 0;
    }
    case IPC_RMID:                  /* les attachements gardent les pages jusqu'au dernier detachement */
        if (maitre(&s->o.perm)) return -EPERM;
        iput(s->ip); s->ip = NULL;
        libere(&s->o);
        return 0;
    }
    return -EINVAL;
}
