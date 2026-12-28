u64 *vm_nouveau(void)
{
    u64 *pml4 = page_alloc(), *pdpt = page_alloc(), *pd = page_alloc();
    if (!pml4 || !pdpt || !pd) {
        if (pml4) page_free(pml4);
        if (pdpt) page_free(pdpt);
        if (pd) page_free(pd);
        return NULL;
    }
    pml4[0] = (u64)pdpt | P | W | U;
    pdpt[0] = (u64)pd_noyau | P | W;
    pdpt[1] = (u64)pd | P | W | U;
    if (ecran_pdpt_case) pdpt[ecran_pdpt_case] = ecran_pdpt_valeur;   /* l'ecran, pour le noyau seul */
    return pml4;
}
