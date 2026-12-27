#define NIPC 32                 /* objets de chaque genre */
#define NMSG 64                 /* messages par file */
#define NSEMS 32                /* semaphores par ensemble */
#define NUNDO 128

struct objet { int pris; struct ipc_perm perm; };
struct message { u8 *page; long type; u64 taille; };
static struct msgq { struct objet o; struct msqid_ds d; struct message m[NMSG]; u64 octets; } files[NIPC];
static struct ensemble { struct objet o; struct semid_ds d; u16 val[NSEMS]; int pid[NSEMS]; } ensembles[NIPC];
static struct segment { struct objet o; struct shmid_ds d; struct inode *ip; } segments[NIPC];
static struct annule { int pid, id, num, adj; } annules[NUNDO];

/* identifiant : numero de reutilisation et place */
static int ident(const struct ipc_perm *p, int i) { return (int)p->__seq * NIPC + i; }
static void *trouve(void *base, u64 pas, int id)
{
    if (id < 0) return NULL;
    struct objet *o = (struct objet *)((char *)base + (u64)(id % NIPC) * pas);
    return o->pris && (int)o->perm.__seq == id / NIPC ? o : NULL;
}
static void libere(struct objet *o) { o->pris = 0; o->perm.__seq = (o->perm.__seq + 1) & 0xFFFF; }
static int acces(const struct ipc_perm *p, int voulu)
{
    if (!cur->euid) return 0;
    int bits = cur->euid == p->uid || cur->euid == p->cuid ? p->mode >> 6 : membre(p->gid) || membre(p->cgid) ? p->mode >> 3 : p->mode;
    return voulu & ~bits & 7 ? -EACCES : 0;
}
static int maitre(const struct ipc_perm *p) { return !cur->euid || cur->euid == p->uid || cur->euid == p->cuid ? 0 : -EPERM; }
/* partie commune de msgget, semget et shmget : objet existant (*cree = 0) ou place neuve (*cree = 1) */
static long obtient(void *base, u64 pas, key_t cle, int drapeaux, int *cree)
{
    *cree = 0;
    if (cle != IPC_PRIVATE) for (int i = 0; i < NIPC; i++) {
        struct objet *o = (struct objet *)((char *)base + i * pas);
        if (!o->pris || o->perm.__key != cle) continue;
        if ((drapeaux & IPC_CREAT) && (drapeaux & IPC_EXCL)) return -EEXIST;
        if (acces(&o->perm, (drapeaux >> 6 | drapeaux >> 3 | drapeaux) & 7)) return -EACCES;
        return ident(&o->perm, i);
    }
    if (cle != IPC_PRIVATE && !(drapeaux & IPC_CREAT)) return -ENOENT;
    for (int i = 0; i < NIPC; i++) {
        struct objet *o = (struct objet *)((char *)base + i * pas);
        if (o->pris) continue;
        o->perm.__key = cle; o->perm.uid = o->perm.cuid = cur->euid; o->perm.gid = o->perm.cgid = cur->egid;
        o->perm.mode = drapeaux & 0777;
        *cree = 1;
        return ident(&o->perm, i);
    }
    return -ENOSPC;
}
static int change_perm(struct ipc_perm *p, const struct ipc_perm *n)
{
    if (n->uid == (uid_t)-1 || n->gid == (gid_t)-1) return -EINVAL;
    p->uid = n->uid; p->gid = n->gid; p->mode = n->mode & 0777;
    return 0;
}

/* ---------- messages ---------- */
static void file_retire(struct msgq *q, int k)
{
    q->octets -= q->m[k].taille;
    page_free(q->m[k].page);
    for (; k + 1 < (int)q->d.msg_qnum; k++) q->m[k] = q->m[k + 1];
    q->d.msg_qnum--;
}
static long msgctl_(int id, int cmd, u64 u)
{
    struct msgq *q;
    if (cmd == IPC_STAT_INDEX) {
        if (id < 0 || id >= NIPC) return -EINVAL;
        q = &files[id];
        if (!q->o.pris) return -ENOENT;
    } else if (!(q = trouve(files, sizeof *files, id))) return -EINVAL;
    switch (cmd) {
    case IPC_STAT: case IPC_STAT_INDEX: {
        if (cmd == IPC_STAT && acces(&q->o.perm, 4)) return -EACCES;
        q->d.msg_perm = q->o.perm; q->d.msg_cbytes = q->octets;
        for (int i = 0; cmd == IPC_STAT_INDEX && i < NFIL; i++)
            if (fils[i].etat != F_LIBRE && fils[i].sem == id + 1 && fils[i].sem_zero >= 2)
                q->d.msg_perm.mode |= fils[i].sem_zero == 2 ? IPC_ATTEND_ENVOI : IPC_ATTEND_RECEPTION;
        if (copyout(u, &q->d, sizeof q->d)) return -EFAULT;
        return cmd == IPC_STAT ? 0 : ident(&q->o.perm, id);
    }
    case IPC_SET: {
        struct msqid_ds n;
        if (maitre(&q->o.perm)) return -EPERM;
        if (copyin(&n, u, sizeof n)) return -EFAULT;
        if (n.msg_qbytes > MSGMNB && cur->euid) return -EPERM;
        if (change_perm(&q->o.perm, &n.msg_perm)) return -EINVAL;
        q->d.msg_qbytes = n.msg_qbytes; q->d.msg_ctime = maintenant();
        reveiller(q);
        return 0;
    }
    case IPC_RMID:
        if (maitre(&q->o.perm)) return -EPERM;
        while (q->d.msg_qnum) file_retire(q, 0);
        libere(&q->o);
        reveiller(q);
        return 0;
    }
    return -EINVAL;
}
