long sys_msync(u64 a, u64 long_, u64 f)
{
    if (a % PAGE || (f & ~7UL) || ((f & MS_ASYNC) && (f & MS_SYNC))) return -EINVAL;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a || !couverte(a, a + HAUT(long_))) return -ENOMEM;
    for (u64 v = a; v < a + long_;) {
        struct region *r = region_de(v);
        if (r->ip && r->partage && (r->prot & PROT_WRITE)) r->ip->mtime = r->ip->ctime = maintenant();
        v = r->fin;
    }
    if (f & MS_SYNC) disque_sync();
    return 0;
}
