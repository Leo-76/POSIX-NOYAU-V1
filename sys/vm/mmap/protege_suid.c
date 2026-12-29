/* Une projection partagee d'un fichier set-uid ou set-gid reste en lecture seule jusqu'a la premiere
   ecriture : la faute retire alors les bits (droits_abaisse), comme le ferait write(). */
int region_prot_partagee(struct region *r)
{
    int prot = r->prot;
    if (r->ip && r->partage && S_ISREG(r->ip->mode) && (r->ip->mode & (S_ISUID | S_ISGID)) && (prot & PROT_WRITE))
        prot = (prot & ~PROT_WRITE) | PROT_READ;
    return prot;
}
/* reprend le droit d'ecriture des projections partagees des fichiers set-uid : celles de ip, dans tous
   les processus (apres chmod), ou toutes celles du processus courant si ip est nul (perte de root) */
void mmap_protege(struct inode *ip)
{
    for (int k = 0; k < NPROC; k++) {
        struct proc *p = &procs[k];
        if (p->etat == LIBRE || !p->pml4 || (!ip && p != cur)) continue;
        for (int i = 0; i < NREGION; i++) {
            struct region *r = &p->regions[i];
            if (!r->fin || !r->ip || !r->partage || (ip && r->ip != ip)) continue;
            int prot = region_prot_partagee(r);
            if (prot != r->prot) for (u64 v = r->debut; v < r->fin; v += PAGE) vm_droits(p->pml4, v, prot);
        }
    }
    vm_active(cur->pml4);
}
