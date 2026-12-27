/* ---------- memoire partagee ---------- */
/* un segment est un fichier sans nom en memoire : l'attacher le projette en MAP_SHARED */
static int attaches(const struct inode *ip)
{
    int n = 0;
    for (int i = 0; i < NPROC; i++) if (procs[i].etat != LIBRE && procs[i].etat != ZOMBIE)
        for (int k = 0; k < NREGION; k++) { struct region *r = &procs[i].regions[k]; n += r->fin && r->shm && r->ip == ip && !r->off; }
    return n;
}
static struct segment *segment_de(const struct inode *ip)
{
    for (int i = 0; i < NIPC; i++) if (segments[i].o.pris && segments[i].ip == ip) return &segments[i];
    return NULL;
}
/* exec et exit detachent : on date le detachement */
void shm_detache_tout(struct proc *p)
{
    for (int k = 0; k < NREGION; k++) {
        struct region *r = &p->regions[k];
        struct segment *s = r->fin && r->shm ? segment_de(r->ip) : NULL;
        if (s) s->d.shm_dtime = maintenant(), s->d.shm_lpid = p->pid;
    }
}
