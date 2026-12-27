/* ---------- semaphores ---------- */
/* oublie les annulations d'un semaphore (num < 0 : de tout l'ensemble) */
static void annules_oublie(int id, int num)
{
    for (int i = 0; i < NUNDO; i++) if (annules[i].pid && annules[i].id == id && (num < 0 || annules[i].num == num)) annules[i].pid = 0;
}
static struct annule *annule_de(int pid, int id, int num)
{
    struct annule *libre = NULL;
    for (int i = 0; i < NUNDO; i++) {
        if (annules[i].pid == pid && annules[i].id == id && annules[i].num == num) return &annules[i];
        if (!annules[i].pid && !libre) libre = &annules[i];
    }
    return libre;
}
static int attendent(int id, int num, int zero)
{
    int n = 0;
    for (int i = 0; i < NFIL; i++) n += fils[i].etat != F_LIBRE && fils[i].sem == id + 1 && fils[i].sem_num == num && fils[i].sem_zero == zero;
    return n;
}
static long semctl_(int id, int num, int cmd, u64 arg)
{
    struct ensemble *s;
    if (cmd == IPC_STAT_INDEX) {
        if (id < 0 || id >= NIPC) return -EINVAL;
        s = &ensembles[id];
        if (!s->o.pris) return -ENOENT;
        s->d.sem_perm = s->o.perm;
        return copyout(arg, &s->d, sizeof s->d) ? -EFAULT : ident(&s->o.perm, id);
    }
    if (!(s = trouve(ensembles, sizeof *ensembles, id))) return -EINVAL;
    int n = (int)s->d.sem_nsems;
    switch (cmd) {
    case IPC_STAT:
        if (acces(&s->o.perm, 4)) return -EACCES;
        s->d.sem_perm = s->o.perm;
        return copyout(arg, &s->d, sizeof s->d);
    case IPC_SET: {
        struct semid_ds d;
        if (maitre(&s->o.perm)) return -EPERM;
        if (copyin(&d, arg, sizeof d)) return -EFAULT;
        if (change_perm(&s->o.perm, &d.sem_perm)) return -EINVAL;
        s->d.sem_ctime = maintenant();
        return 0;
    }
    case IPC_RMID:
        if (maitre(&s->o.perm)) return -EPERM;
        annules_oublie(id, -1);
        libere(&s->o);
        reveiller(s);
        return 0;
    case GETALL:
        if (acces(&s->o.perm, 4)) return -EACCES;
        return copyout(arg, s->val, n * sizeof *s->val);
    case SETALL: {
        u16 v[NSEMS];
        if (acces(&s->o.perm, 2)) return -EACCES;
        if (copyin(v, arg, n * sizeof *v)) return -EFAULT;
        for (int i = 0; i < n; i++) if (v[i] > SEMVMX) return -ERANGE;
        memcpy(s->val, v, n * sizeof *v);
        annules_oublie(id, -1);
        s->d.sem_ctime = maintenant();
        reveiller(s);
        return 0;
    }
    }
    if (num < 0 || num >= n) return -EINVAL;
    switch (cmd) {
    case GETVAL: case GETPID: case GETNCNT: case GETZCNT:
        if (acces(&s->o.perm, 4)) return -EACCES;
        return cmd == GETVAL ? s->val[num] : cmd == GETPID ? s->pid[num] : attendent(id, num, cmd == GETZCNT);
    case SETVAL:
        if (acces(&s->o.perm, 2)) return -EACCES;
        if ((int)arg < 0 || (int)arg > SEMVMX) return -ERANGE;
        s->val[num] = (u16)arg; s->pid[num] = cur->pid;
        annules_oublie(id, num);
        s->d.sem_ctime = maintenant();
        reveiller(s);
        return 0;
    }
    return -EINVAL;
}
