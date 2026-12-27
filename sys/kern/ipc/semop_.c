static long semop_(int id, u64 u, u64 nops)
{
    struct sembuf op[SEMOPM];
    if (!nops) return -EINVAL;
    if (nops > SEMOPM) return -E2BIG;
    if (copyin(op, u, nops * sizeof *op)) return -EFAULT;
    for (;;) {
        struct ensemble *s = trouve(ensembles, sizeof *ensembles, id);
        if (!s) return -EINVAL;
        int change = 0;
        for (u64 i = 0; i < nops; i++) { if (op[i].sem_num >= s->d.sem_nsems) return -EFBIG; change |= op[i].sem_op != 0; }
        if (acces(&s->o.perm, change ? 2 : 4)) return -EACCES;
        /* essai a blanc : tout ou rien */
        long val[NSEMS];
        for (int i = 0; i < NSEMS; i++) val[i] = s->val[i];
        u64 bloque = nops;
        for (u64 i = 0; i < nops; i++) {
            long v = val[op[i].sem_num] + op[i].sem_op;
            if (op[i].sem_op ? v < 0 : v != 0) { bloque = i; break; }
            if (v > SEMVMX) return -ERANGE;
            val[op[i].sem_num] = v;
        }
        if (bloque == nops) {
            /* les annulations sont reservees avant de toucher aux valeurs */
            struct annule avant[NUNDO];
            memcpy(avant, annules, sizeof avant);
            for (u64 i = 0; i < nops; i++) if ((op[i].sem_flg & SEM_UNDO) && op[i].sem_op) {
                struct annule *a = annule_de(cur->pid, id, op[i].sem_num);
                int adj = (a && a->pid ? a->adj : 0) - op[i].sem_op;
                if (!a || adj > SEMVMX || adj < -SEMVMX) { memcpy(annules, avant, sizeof avant); return a ? -ERANGE : -ENOSPC; }
                *a = (struct annule){ cur->pid, id, op[i].sem_num, adj };
            }
            for (u64 i = 0; i < nops; i++) { s->val[op[i].sem_num] = (u16)val[op[i].sem_num]; s->pid[op[i].sem_num] = cur->pid; }
            s->d.sem_otime = maintenant();
            if (change) reveiller(s);
            return 0;
        }
        if (op[bloque].sem_flg & IPC_NOWAIT) return -EAGAIN;
        moi->sem = id + 1; moi->sem_num = op[bloque].sem_num; moi->sem_zero = !op[bloque].sem_op;
        int coupe = dormir(s);
        moi->sem = 0;
        if (coupe) return -EINTR;
        if (!trouve(ensembles, sizeof *ensembles, id)) return -EIDRM;
    }
}
