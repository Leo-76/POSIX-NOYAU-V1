/* la memoire n'est jamais echangee : verrouiller revient a verifier la plage */
long sys_mlock(u64 a, u64 long_)
{
    if (!long_) return 0;
    if (a < USER_BASE || a >= USER_TOP || long_ > USER_TOP - a) return -ENOMEM;
    for (u64 v = a & ~(PAGE - 1); v < a + long_; v += PAGE) if (!vm_phys(cur->pml4, v, 0)) return -ENOMEM;
    return 0;
}
