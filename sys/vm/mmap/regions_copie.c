void regions_copie(struct proc *dst, struct proc *src)
{
    memcpy(dst->regions, src->regions, sizeof dst->regions);
    for (int i = 0; i < NREGION; i++) if (dst->regions[i].fin && dst->regions[i].ip) iget(dst->regions[i].ip);
}
