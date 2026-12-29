int setrlimit(int r, const struct rlimit *l)
{
    if (r < RLIMIT_CORE || r > RLIMIT_AS) EN_ERREUR(EINVAL);
    struct noyau_limite n = { l->rlim_cur, l->rlim_max };
    return syscall(SYS_setrlimit, (long)&n, r, 0);
}
