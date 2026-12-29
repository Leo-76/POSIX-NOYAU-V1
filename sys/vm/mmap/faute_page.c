/* faute sur une page absente, ou premiere ecriture sur une page tenue en lecture seule : 1 traitee, 0 faute ordinaire, -1 au-dela de la fin du fichier */
int faute_page(u64 va, int ecriture)
{
    struct region *r = region_de(va);
    if (!r || !r->ip || !r->partage || !(r->prot & (ecriture ? PROT_WRITE : PROT_READ | PROT_EXEC))) return 0;
    va &= ~(PAGE - 1);
    if (vm_phys(cur->pml4, va, 0)) {
        if (!ecriture || vm_phys(cur->pml4, va, 1)) return 0;
        droits_abaisse(r->ip);
        vm_droits(cur->pml4, va, r->prot);
        vm_active(cur->pml4);
        return 1;
    }
    if (r->off + (va - r->debut) >= r->ip->size) return -1;
    if (region_pose_partagee(r, va)) return 0;
    vm_compteurs.lues++;
    vm_active(cur->pml4);
    return 1;
}
