/* les pages partent avec vm_detruit ; restent les references aux fichiers */
void regions_libere(struct proc *p)
{
    for (int i = 0; i < NREGION; i++) if (p->regions[i].fin && p->regions[i].ip) iput(p->regions[i].ip);
    memset(p->regions, 0, sizeof p->regions);
}
