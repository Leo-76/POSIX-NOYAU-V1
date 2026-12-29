long mmap_detache(u64 a, struct inode **ip)
{
    struct region *r = region_de(a);
    if (!r || !r->shm || r->debut != a || r->off) return -EINVAL;
    *ip = r->ip;
    u64 b = a + HAUT(r->ip->size);
    if (region_coupe(b)) return -ENOMEM;
    region_retire(a, b);
    vm_active(cur->pml4);
    return 0;
}
