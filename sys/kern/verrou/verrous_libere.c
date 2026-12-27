#define NVERROU 128
#define INFINI 0x7fffffffffffffffL
static struct verrou { struct inode *ip; int pid, type; long debut, fin; } v[NVERROU];  /* fin incluse */
static int attend_pid[NPROC];     /* detection d'interblocage : qui attend qui */

static struct verrou *conflit(struct inode *ip, int type, long a, long b)
{
    for (int i = 0; i < NVERROU; i++)
        if (v[i].ip == ip && v[i].pid != cur->pid && v[i].debut <= b && v[i].fin >= a && (type == F_WRLCK || v[i].type == F_WRLCK))
            return &v[i];
    return NULL;
}
static struct verrou *libre(void) { for (int i = 0; i < NVERROU; i++) if (!v[i].ip) return &v[i]; return NULL; }
/* retire [a, b] des verrous du processus, en coupant ceux qui depassent */
static int retire(struct inode *ip, long a, long b)
{
    for (int i = 0; i < NVERROU; i++) {
        struct verrou *x = &v[i];
        if (x->ip != ip || x->pid != cur->pid || x->debut > b || x->fin < a) continue;
        if (x->debut < a && x->fin > b) {
            struct verrou *n = libre();
            if (!n) return -ENOLCK;
            *n = *x; n->debut = b + 1; x->fin = a - 1;
        } else if (x->debut < a) x->fin = a - 1;
        else if (x->fin > b) x->debut = b + 1;
        else x->ip = NULL;
    }
    return 0;
}
void verrous_libere(struct inode *ip, int pid)
{
    int n = 0;
    for (int i = 0; i < NVERROU; i++) if (v[i].ip == ip && v[i].pid == pid) v[i].ip = NULL, n++;
    if (n) reveiller(v);
}
