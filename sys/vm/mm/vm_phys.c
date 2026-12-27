u64 vm_phys(u64 *pml4, u64 va, int ecriture)
{
    u64 *e = entree(pml4, va, 0);
    if (!e || !(*e & P) || (ecriture && !(*e & W))) return 0;
    return (u64)ADR(*e) | (va & (PAGE - 1));
}
