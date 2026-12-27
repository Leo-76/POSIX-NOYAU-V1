/* IPC System V : files de messages, ensembles de semaphores, segments de memoire partagee.
   Le noyau n'est pas preemptible : chaque operation est atomique entre deux attentes. */
#include "k.h"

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

/* ---------- memoire partagee ---------- */
/* un segment est un fichier sans nom en memoire : l'attacher le projette en MAP_SHARED */
static int attaches(const struct inode *ip)
{
    int n = 0;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].etat != ZOMBIE)
        for (int k = 0; k < NREGION; k++) { struct region *r = &procs[i].regions[k]; n += r->fin && r->shm && r->ip == ip && !r->off; }
    return n;
}
static struct segment *segment_de(const struct inode *ip)
{
    for (int i = 0; i < NIPC; i++) if (segments[i].o.pris && segments[i].ip == ip) return &segments[i];
    return NULL;
}
/* exec et exit detachent : on date le detachement */
void shm_detache_tout(struct proc *p)
{
    for (int k = 0; k < NREGION; k++) {
        struct region *r = &p->regions[k];
        struct segment *s = r->fin && r->shm ? segment_de(r->ip) : NULL;
        if (s) s->d.shm_dtime = maintenant(), s->d.shm_lpid = p->pid;
    }
}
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
/* a la fin d'un processus : ses operations SEM_UNDO sont annulees */
void ipc_fin(int pid)
{
    for (int i = 0; i < NUNDO; i++) if (annules[i].pid == pid) {
        struct ensemble *s = trouve(ensembles, sizeof *ensembles, annules[i].id);
        annules[i].pid = 0;
        if (!s) continue;
        int num = annules[i].num, v = s->val[num] + annules[i].adj;
        s->val[num] = v < 0 ? 0 : v > SEMVMX ? SEMVMX : v;
        s->pid[num] = pid;
        s->d.sem_otime = maintenant();
        reveiller(s);
    }
}
