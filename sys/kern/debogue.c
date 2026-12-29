/* ptrace (pour adb) et releve de profil (pour prof) */
#include "k.h"
#include "debogue.h"

#define PAGES_PROF 16
#define PAR_PAGE (PAGE / 4)

static struct fil *fil_de(struct proc *p)
{
    for (int i = 0; i < NFIL; i++) if (fils[i].etat != F_LIBRE && fils[i].p == p) return &fils[i];
    return NULL;
}
/* 8 octets a une adresse du programme suivi ; 0 si elle n'est pas la */
static int transfert(struct proc *p, u64 adr, u8 *o, int ecriture)
{
    if (adr < USER_BASE || adr > USER_TOP - 8) return 0;
    for (int i = 0; i < 8; i++) {
        u64 ph = vm_debogue(p->pml4, adr + i, ecriture);
        if (!ph) return 0;
        if (ecriture) *(u8 *)ph = o[i]; else o[i] = *(u8 *)ph;
    }
    return 1;
}
long ptrace_appel(int req, int pid, u64 adr, u64 donnee)
{
    if (req == PT_TRACEME) { if (cur->sans_trace) return -EPERM; cur->suivi = 1; return 0; }
    struct proc *p = NULL;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].pid == pid) p = &procs[i];
    if (!p || !p->suivi || p->ppid != cur->pid) return -ESRCH;
    if (req == PT_KILL) { p->suivi = 0; signal_envoie(p, SIGKILL); return 0; }
    struct fil *f = fil_de(p);
    if (p->etat != ARRETE || !f || !f->tf) return -ESRCH;
    u64 mot;
    struct regs r;
    switch (req) {
    case PT_PEEK:
        if (!transfert(p, adr, (u8 *)&mot, 0)) return -EIO;
        return copyout(donnee, &mot, 8) ? -EFAULT : 0;
    case PT_POKE:
        mot = donnee;
        return transfert(p, adr, (u8 *)&mot, 1) ? 0 : -EIO;
    case PT_GETREGS:
        return copyout(donnee, f->tf, sizeof r) ? -EFAULT : 0;
    case PT_SETREGS:
        if (copyin(&r, donnee, sizeof r)) return -EFAULT;
        if (r.rip >= USER_TOP || r.rsp >= USER_TOP) return -EIO;     /* sinon iretq fauterait dans le noyau */
        r.cs = f->tf->cs; r.ss = f->tf->ss; r.vec = f->tf->vec; r.err = f->tf->err;
        r.rflags = (f->tf->rflags & ~0xDD5UL) | (r.rflags & 0xDD5);  /* les seuls indicateurs arithmetiques */
        memcpy(f->tf, &r, sizeof r);
        return 0;
    case PT_CONT: case PT_STEP:
        if (donnee >= NSIG) return -EINVAL;
        if (req == PT_STEP) f->tf->rflags |= 0x100; else f->tf->rflags &= ~0x100UL;
        p->suivi_sig = donnee;
        p->etat = VIVANT;
        return 0;
    }
    return -EINVAL;
}

/* ---------- profil ---------- */
void prof_libere(struct proc *p)
{
    for (int i = 0; i < PAGES_PROF; i++) if (p->prof_pages[i]) page_free(p->prof_pages[i]), p->prof_pages[i] = NULL;
}
void prof_arrete(struct proc *p)
{
    prof_libere(p);
    if (p->prof) iput(p->prof), p->prof = NULL;
}
long prof_pose(u64 chemin)
{
    char nom[PATH_MAX];
    struct inode *ip;
    long r = copyinstr(nom, chemin, sizeof nom);
    if (r < 0) return r;
    if ((r = namei(nom, &ip)) || (r = permission(ip, W_OK))) return r;
    if (!S_ISREG(ip->mode)) return -EINVAL;
    iget(ip);
    prof_arrete(cur);
    cur->prof = ip;
    return 0;
}
void prof_tic(u64 rip)
{
    u64 c = (rip - USER_BASE) / PROF_CASE;
    if (c >= PAGES_PROF * PAR_PAGE) return;
    u32 **page = &cur->prof_pages[c / PAR_PAGE];
    if (!*page && !(*page = page_alloc())) return;
    (*page)[c % PAR_PAGE]++;
}
void prof_fin(void)
{
    if (!cur->prof) return;
    u64 o = 0;
    inode_tronque(cur->prof, 0);
    o += inode_ecrit(cur->prof, PROF_MAGIE, o, 8) == 8 ? 8 : 0;
    for (u64 i = 0; o && i < PAGES_PROF; i++) {
        if (!cur->prof_pages[i]) continue;
        for (u64 k = 0; k < PAR_PAGE; k++) {
            if (!cur->prof_pages[i][k]) continue;
            struct prof_case c = { (u32)(USER_BASE + (i * PAR_PAGE + k) * PROF_CASE), cur->prof_pages[i][k] };
            if (inode_ecrit(cur->prof, &c, o, sizeof c) != sizeof c) break;
            o += sizeof c;
        }
    }
    prof_arrete(cur);
}
