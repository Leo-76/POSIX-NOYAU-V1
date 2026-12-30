/* Table de routage : arbre binaire sur les bits de l'adresse, le prefixe le plus long l'emporte. Adaptee de
   l'ancien noyau hybride. L'arbre, en memoire fixe, est refait a chaque changement. Inclus dans
   sys/net/sock.c, avant netinet/ip.c. */

struct nrt { struct nrt *fils[2]; int route; };           /* -1 : pas de route ici */
#define NSTAT 16
#define NNOEUD ((NSTAT + 2) * 32 + 1)
static struct nrt noeuds[NNOEUD];
static int pris;
static struct reseau_route statiques[NSTAT];
static int nstat;
static u32 passerelles[NSTAT + 2];

static struct nrt *neuf(void)
{
    struct nrt *n = &noeuds[pris++];
    n->fils[0] = n->fils[1] = NULL;
    n->route = -1;
    return n;
}
static u32 hote(u32 a) { return a >> 24 | (a >> 8 & 0xff00) | (a << 8 & 0xff0000) | a << 24; }
static int longueur(u32 masque)                             /* -1 si les bits ne se suivent pas */
{
    u32 m = hote(masque);
    int n = 0;
    while (n < 32 && m >> (31 - n) & 1) n++;
    return n < 32 && m << n ? -1 : n;
}
static void pose(u32 dest, u32 masque, u32 via, int rang)
{
    struct nrt *r = &noeuds[0];
    u32 a = hote(dest);
    for (int i = 0, m = longueur(masque); i < m; i++) {
        int b = a >> (31 - i) & 1;
        if (!r->fils[b]) r->fils[b] = neuf();
        r = r->fils[b];
    }
    r->route = rang;
    passerelles[rang] = via;
}
/* le reseau de la carte, la passerelle par defaut, puis les routes ajoutees ; pile eteinte : table vide */
void route_refait(const struct reseau_ip *c)
{
    pris = 0;
    neuf();
    if (!c->adresse) { nstat = 0; return; }
    if (longueur(c->masque) >= 0) pose(c->adresse & c->masque, c->masque, 0, 0);
    if (c->passerelle) pose(0, 0, c->passerelle, 1);
    for (int i = 0; i < nstat; i++) pose(statiques[i].dest, statiques[i].masque, statiques[i].via, i + 2);
}
/* le voisin a qui remettre un paquet pour dest ; 0 : pas de route */
u32 route_voisin(u32 dest)
{
    const struct nrt *r = &noeuds[0];
    u32 a = hote(dest);
    int trouve = -1;
    for (int i = 0; r && pris; i++) {
        if (r->route >= 0) trouve = r->route;
        if (i == 32) break;
        r = r->fils[a >> (31 - i) & 1];
    }
    if (trouve < 0) return 0;
    return passerelles[trouve] ? passerelles[trouve] : dest;
}
long route_change(int ajoute, const struct reseau_route *x, const struct reseau_ip *c)
{
    if (!c->adresse) return -ENETUNREACH;
    if (longueur(x->masque) < 0 || (x->dest & ~x->masque)) return -EINVAL;
    int i = 0;
    while (i < nstat && !(statiques[i].dest == x->dest && statiques[i].masque == x->masque)) i++;
    if (ajoute) {
        if (i < nstat) return -EEXIST;
        if (nstat == NSTAT) return -ENOSPC;
        if (!x->via || (x->via & c->masque) != (c->adresse & c->masque)) return -ENETUNREACH;
        statiques[nstat++] = *x;
    } else {
        if (i == nstat) return -ESRCH;
        statiques[i] = statiques[--nstat];
    }
    route_refait(c);
    return 0;
}
int route_lit(int rang, struct reseau_route *x)
{
    if (rang < 0 || rang >= nstat) return -1;
    *x = statiques[rang];
    return 0;
}
