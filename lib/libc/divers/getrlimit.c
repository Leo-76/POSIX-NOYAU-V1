/* ---------- ressources : les limites sont celles, fixes, du noyau ---------- */
int getrlimit(int r, struct rlimit *l)
{
    struct noyau_limite n;
    if (r < RLIMIT_CORE || r > RLIMIT_AS) EN_ERREUR(EINVAL);
    if (syscall(SYS_getrlimit, (long)&n, r, 0)) return -1;
    l->rlim_cur = n.cur; l->rlim_max = n.max;
    return 0;
}
