int setrlimit(int r, const struct rlimit *l)
{
    struct rlimit a;
    if (getrlimit(r, &a)) return -1;
    if (l->rlim_cur > l->rlim_max) EN_ERREUR(EINVAL);
    if (r == RLIMIT_FSIZE) {
        struct noyau_limite n = { l->rlim_cur, l->rlim_max };
        return syscall(SYS_setrlimit, (long)&n, 0, 0);
    }
    if (l->rlim_cur == a.rlim_cur && l->rlim_max == a.rlim_max) return 0;
    EN_ERREUR(EPERM);                   /* le noyau ne sait pas changer une limite : on ne fait pas semblant */
}
