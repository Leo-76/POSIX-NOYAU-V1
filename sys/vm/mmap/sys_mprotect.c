long sys_mprotect(u64 a, u64 long_, u64 prot)
{
    if (a % PAGE || (prot & ~7UL)) return -EINVAL;
    if (!long_) return 0;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -ENOMEM;
    u64 b = a + HAUT(long_);
    if (!couverte(a, b)) return -ENOMEM;
    for (u64 v = a; v < b;) { struct region *r = region_de(v); if (prot & ~(u64)r->max) return -EACCES; v = r->fin; }
    if (coupe(a) || coupe(b)) return -ENOMEM;
    for (u64 v = a; v < b;) {
        struct region *r = region_de(v);
        r->prot = (u8)prot;
        for (; v < r->fin; v += PAGE) vm_droits(cur->pml4, v, prot_partagee(r));
    }
    vm_active(cur->pml4);
    return 0;
}
