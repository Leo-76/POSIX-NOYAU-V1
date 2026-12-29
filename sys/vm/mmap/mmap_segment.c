/* shmat : le segment entier, a l'adresse demandee (libre) ou a une place libre */
long mmap_segment(struct inode *ip, u64 adr, int prot)
{
    u64 n = HAUT(ip->size), a = adr;
    if (adr) { if (adr < MMAP_BAS || adr + n > MMAP_HAUT || !region_libre_entre(adr, adr + n)) return -EINVAL; }
    else if (!(a = region_cherche_place(n))) return -ENOMEM;
    struct region *r = region_libre();
    if (!r) return -EMFILE;
    *r = (struct region){ a, a + n, 0, iget(ip), (u8)prot, (u8)prot, 1, 1 };
    for (u64 v = a; v < a + n; v += PAGE) { int e = region_pose_partagee(r, v); if (e) { region_retire(a, a + n); return e; } }
    vm_active(cur->pml4);
    return (long)a;
}
