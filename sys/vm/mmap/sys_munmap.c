long sys_munmap(u64 a, u64 long_)
{
    if (a % PAGE || !long_ || a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -EINVAL;
    u64 b = a + HAUT(long_);
    if (coupe(a) || coupe(b)) return -ENOMEM;
    retire(a, b);
    vm_active(cur->pml4);
    return 0;
}
