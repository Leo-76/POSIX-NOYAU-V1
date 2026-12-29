#define HAUT(x) (((x) + PAGE - 1) & ~(PAGE - 1))

static struct region *region_libre(void)
{
    for (int i = 0; i < NREGION; i++) if (!cur->regions[i].fin) return &cur->regions[i];
    return NULL;
}
static struct region *region_de(u64 va)
{
    for (int i = 0; i < NREGION; i++) if (cur->regions[i].fin && va >= cur->regions[i].debut && va < cur->regions[i].fin) return &cur->regions[i];
    return NULL;
}
/* toute la plage [a, b) est-elle projetee ? */
static int couverte(u64 a, u64 b)
{
    while (a < b) { struct region *r = region_de(a); if (!r) return 0; a = r->fin; }
    return 1;
}
/* coupe la region qui enjambe l'adresse va */
static int coupe(u64 va)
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
static void retire(u64 a, u64 b)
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
static int libre_entre(u64 a, u64 b)
{
    for (int i = 0; i < NREGION; i++) if (cur->regions[i].fin && cur->regions[i].debut < b && cur->regions[i].fin > a) return 0;
    return 1;
}
static u64 cherche_place(u64 n)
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
static int pose_partagee(struct region *r, u64 va)
{
    u64 pos = r->off + (va - r->debut);
    if (pos >= r->ip->size) return 0;
    u8 *p = inode_page(r->ip, pos / PAGE);
    if (!p) return -ENOMEM;
    page_ref(p);
    int e = vm_pose(cur->pml4, va, (u64)p, prot_partagee(r), 1);
    if (e) page_free(p);
    return e;
}
long sys_mmap(u64 u)
{
    struct mmap_args m;
    if (copyin(&m, u, sizeof m)) return -EFAULT;
    int type = m.drapeaux & (MAP_SHARED | MAP_PRIVATE);
    if (!m.longueur || (type != MAP_SHARED && type != MAP_PRIVATE) || (m.prot & ~7)) return -EINVAL;
    if (!(m.drapeaux & MAP_ANONYMOUS) && (u64)m.decalage + m.longueur < m.longueur) return -EOVERFLOW;
    if (m.longueur > MMAP_HAUT - MMAP_BAS) return -ENOMEM;
    u64 n = HAUT(m.longueur);
    struct inode *ip = NULL; int max = PROT_READ | PROT_WRITE | PROT_EXEC;
    if (!(m.drapeaux & MAP_ANONYMOUS)) {
        struct file *f = fd_get(m.fd);
        if (!f) return -EBADF;
        if (m.decalage % (long)PAGE) return -EINVAL;
        if (f->pipe || !f->ip) return -ENODEV;
        if ((f->flags & O_ACCMODE) == O_WRONLY) return -EACCES;
        if (type == MAP_SHARED && (f->flags & O_ACCMODE) != O_RDWR) { if (m.prot & PROT_WRITE) return -EACCES; max &= ~PROT_WRITE; }
        if (S_ISCHR(f->ip->mode) && f->ip->rdev == 3) ip = NULL;       /* /dev/zero */
        else if (!S_ISREG(f->ip->mode)) return -ENODEV;
        else ip = f->ip;
        if (m.decalage < 0 || (u64)m.decalage > (1UL << 40)) return -EOVERFLOW;
        if (ip && (u64)m.decalage + n > 512 * PAGE) return -ENXIO;
    }
    u64 a;
    if (m.drapeaux & MAP_FIXED) {
        a = m.adresse;
        if (a % PAGE) return -EINVAL;
        if (a < MMAP_BAS || a + n > MMAP_HAUT || a + n < a) return -ENOMEM;
        if (coupe(a) || coupe(a + n)) return -ENOMEM;
        retire(a, a + n);
    } else {
        a = m.adresse & ~(PAGE - 1);
        if (!(a >= MMAP_BAS && a < MMAP_HAUT && a + n <= MMAP_HAUT && libre_entre(a, a + n))) a = cherche_place(n);
        if (!a) return -ENOMEM;
    }
    if (vm_taille(cur) + n > cur->lim[6].cur) return -ENOMEM;
    struct region *r = region_libre();
    if (!r) return -ENOMEM;
    if (!ip && n / PAGE >= pages_libres()) return -ENOMEM;
    *r = (struct region){ a, a + n, ip ? (u64)m.decalage : 0, ip ? iget(ip) : NULL, (u8)m.prot, (u8)max, type == MAP_SHARED, 0 };
    for (u64 v = a; v < a + n; v += PAGE) {
        int e = 0;
        if (ip && type == MAP_SHARED) e = pose_partagee(r, v);
        else {
            void *p = page_alloc();
            if (!p) e = -ENOMEM;
            else {
                if (ip) inode_lit(ip, p, r->off + (v - a), PAGE);
                e = vm_pose(cur->pml4, v, (u64)p, m.prot, type == MAP_SHARED);
                if (e) page_free(p);
            }
        }
        if (e) { retire(a, a + n); return e; }
    }
    if (ip) ip->atime = maintenant();
    vm_active(cur->pml4);
    return (long)a;
}
