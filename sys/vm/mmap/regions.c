/* recherche, coupe et retrait des regions du processus courant */
struct region *region_libre(void)
{
    for (int i = 0; i < NREGION; i++) if (!cur->regions[i].fin) return &cur->regions[i];
    return NULL;
}
struct region *region_de(u64 va)
{
    for (int i = 0; i < NREGION; i++) if (cur->regions[i].fin && va >= cur->regions[i].debut && va < cur->regions[i].fin) return &cur->regions[i];
    return NULL;
}
/* toute la plage [a, b) est-elle projetee ? */
int region_couverte(u64 a, u64 b)
{
    while (a < b) { struct region *r = region_de(a); if (!r) return 0; a = r->fin; }
    return 1;
}
/* coupe la region qui enjambe l'adresse va */
int region_coupe(u64 va)
{
    struct region *r = region_de(va);
    if (!r || r->debut == va) return 0;
    struct region *n = region_libre();
    if (!n) return -ENOMEM;
    *n = *r;
    n->debut = va; n->off += va - r->debut; r->fin = va;
    if (n->ip) iget(n->ip);
    return 0;
}
void region_retire(u64 a, u64 b)
{
    for (int i = 0; i < NREGION; i++) {
        struct region *r = &cur->regions[i];
        if (!r->fin || r->debut < a || r->fin > b) continue;
        /* ce qui a ete ecrit apres la fin du fichier, dans sa derniere page, ne reste pas */
        if (r->ip && r->partage && r->ip->size % PAGE && r->off + (r->fin - r->debut) >= r->ip->size && r->off < r->ip->size) {
            u8 *p = inode_page(r->ip, r->ip->size / PAGE);
            if (p) memset(p + r->ip->size % PAGE, 0, PAGE - r->ip->size % PAGE);
        }
        for (u64 v = r->debut; v < r->fin; v += PAGE) vm_retire(cur->pml4, v);
        if (r->ip) iput(r->ip);
        memset(r, 0, sizeof *r);
    }
}
int region_libre_entre(u64 a, u64 b)
{
    for (int i = 0; i < NREGION; i++) if (cur->regions[i].fin && cur->regions[i].debut < b && cur->regions[i].fin > a) return 0;
    return 1;
}
u64 region_cherche_place(u64 n)
{
    for (u64 a = MMAP_BAS; a + n <= MMAP_HAUT;) {
        u64 suite = 0;
        for (int i = 0; i < NREGION; i++) {
            struct region *r = &cur->regions[i];
            if (r->fin && r->debut < a + n && r->fin > a && r->fin > suite) suite = r->fin;
        }
        if (!suite) return a;
        a = suite;
    }
    return 0;
}
/* page d'un fichier pour une projection partagee ; au-dela de la fin : rien (SIGBUS a l'acces) */
int region_pose_partagee(struct region *r, u64 va)
{
    u64 pos = r->off + (va - r->debut);
    if (pos >= r->ip->size) return 0;
    u8 *p = inode_page(r->ip, pos / PAGE);
    if (!p) return -ENOMEM;
    page_ref(p);
    int e = vm_pose(cur->pml4, va, (u64)p, region_prot_partagee(r), 1);
    if (e) page_free(p);
    return e;
}
