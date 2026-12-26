/* select et pselect : on reexamine les descripteurs a chaque tic */
#include "k.h"
static int pret(struct file *f, int ecriture)
{
    struct pipe *p = f->pipe;
    if (p) return ecriture ? !p->lecteurs || p->ecrit - p->lu < PIPE_BUF : p->lu != p->ecrit || !p->ecrivains;
    if (!ecriture && S_ISCHR(f->ip->mode) && f->ip->rdev == 1) return tty_pret();
    return 1;
}
long sys_select(u64 u)
{
    struct sel s; u64 voulu[3] = { 0, 0, 0 }, fin = 0, masque = 0;
    if (copyin(&s, u, sizeof s)) return -EFAULT;
    if (s.nfds < 0 || s.nfds > 1024) return -EINVAL;
    u64 *ens[3] = { s.lit, s.ecrit, s.except };
    u64 valides = s.nfds >= 64 ? ~0UL : (1UL << s.nfds) - 1;
    for (int k = 0; k < 3; k++) if (ens[k]) {
        if (copyin(&voulu[k], (u64)ens[k], 8)) return -EFAULT;
        voulu[k] &= valides;
    }
    for (int i = 0; i < 64; i++) if (((voulu[0] | voulu[1] | voulu[2]) >> i & 1) && !fd_get(i)) return -EBADF;
    if (s.delai) {
        struct timespec t;
        if (copyin(&t, (u64)s.delai, sizeof t)) return -EFAULT;
        if (t.tv_sec < 0 || t.tv_nsec < 0 || t.tv_nsec >= 1000000000) return -EINVAL;
        fin = tics + t.tv_sec * HZ + (t.tv_nsec + 1000000000 / HZ - 1) / (1000000000 / HZ);
    }
    if (s.masque) {
        if (copyin(&masque, (u64)s.masque, 8)) return -EFAULT;
        moi->masque_sauve = moi->bloques; moi->a_masque_sauve = 1;
        moi->bloques = masque & ~(BIT(SIGKILL) | BIT(SIGSTOP));
    }
    for (;;) {
        u64 trouve[3] = { 0, 0, 0 }; int n = 0;
        for (int k = 0; k < 2; k++) for (int i = 0; i < 64; i++)
            if ((voulu[k] >> i & 1) && (!fd_get(i) || pret(fd_get(i), k))) trouve[k] |= 1UL << i, n++;
        if (n || (s.delai && tics >= fin)) {
            for (int k = 0; k < 3; k++) if (ens[k] && copyout((u64)ens[k], &trouve[k], 8)) return -EFAULT;
            if (s.masque) moi->bloques = moi->masque_sauve, moi->a_masque_sauve = 0;
            return n;
        }
        moi->reveil = tics + 1;
        int coupe = dormir(&moi->reveil);
        moi->reveil = 0;
        if (coupe) return -EINTR;
    }
}
