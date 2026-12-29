#define NSOCK 64
#define NPAGE 4
#define SBUF (NPAGE * PAGE)
#define NATT SOMAXCONN
#define NDROITS 4
#define NFDS 8
#define ADRMAX sizeof(struct sockaddr_un)

struct droits { u32 pos; int n; struct file *f[NFDS]; };
struct sock {
    u8 utilise, lie, ecoute, connecte, ferme_l, ferme_e, fin, enfant;
    int domaine, type, protocole, erreur;
    u8 *page[NPAGE];
    u32 lu, ecrit;                       /* file de reception ; en messages, chacun a son en-tete */
    struct sock *pair;
    char adr[ADRMAX], adr_pair[ADRMAX];
    int adr_n, pair_n;
    struct inode *noeud;                 /* AF_UNIX : le fichier cree par bind */
    struct sock *att[NATT]; int natt, arriere;
    struct droits droits[NDROITS]; int ndroits;
    u64 delai_l, delai_e;                /* SO_RCVTIMEO et SO_SNDTIMEO, en tics */
    u32 options;                         /* drapeaux de SO_*, un bit par numero */
    int nodelay;
    struct linger linger;
    void *tcp;                           /* connexion vers l'exterieur (netinet) */
};
struct entete { u16 n; u8 ndroits, nadr; };
static struct sock socks[NSOCK];

static int messages(struct sock *s) { return s->type != SOCK_STREAM; }
static int a_connexion(struct sock *s) { return s->type != SOCK_DGRAM; }
static int internet(int domaine) { return domaine == AF_INET || domaine == AF_INET6; }
static u16 echange(u16 v) { return (u16)(v << 8 | v >> 8); }
static u32 octet_de(struct sock *s, u32 i) { return i % SBUF; }
static void met(struct sock *s, const void *src, u32 n)
{
    const u8 *c = src;
    for (u32 i = 0; i < n; i++, s->ecrit++) s->page[octet_de(s, s->ecrit) / PAGE][s->ecrit % PAGE] = c[i];
}
static void prend(struct sock *s, u32 pos, void *dst, u32 n)
{
    u8 *c = dst;
    for (u32 i = 0; i < n; i++, pos++) c[i] = s->page[octet_de(s, pos) / PAGE][pos % PAGE];
}
static u32 place(struct sock *s) { return SBUF - (s->ecrit - s->lu); }

static struct sock *sock_alloue(int domaine, int type, int protocole)
{
    for (int i = 0; i < NSOCK; i++) if (!socks[i].utilise) {
        struct sock *s = &socks[i];
        memset(s, 0, sizeof *s);
        for (int k = 0; k < NPAGE; k++) if (!(s->page[k] = page_alloc())) { while (k) page_free(s->page[--k]); return NULL; }
        s->utilise = 1; s->domaine = domaine; s->type = type; s->protocole = protocole;
        return s;
    }
    return NULL;
}
static void lache_droits(struct droits *d) { for (int i = 0; i < d->n; i++) file_lache(d->f[i]); d->n = 0; }
static void retire_droits(struct sock *s) { memmove(s->droits, s->droits + 1, --s->ndroits * sizeof *s->droits); }

void sock_ferme(struct sock *s)
{
    tcp_ferme(s);
    while (s->natt) sock_ferme(s->att[--s->natt]);
    for (int i = 0; i < NSOCK; i++) {
        struct sock *p = &socks[i];
        if (!p->utilise || p->pair != s) continue;
        p->pair = NULL;
        if (a_connexion(p)) { p->fin = 1; if (s->lu != s->ecrit || (s->enfant && !s->connecte)) p->erreur = ECONNRESET; }
        reveiller(p);
    }
    s->utilise = 0;
    reveiller(s);
    if (s->noeud) iput(s->noeud);
    s->noeud = NULL;
    while (s->ndroits) { struct droits d = s->droits[0]; retire_droits(s); lache_droits(&d); }
    for (int k = 0; k < NPAGE; k++) page_free(s->page[k]);
}
