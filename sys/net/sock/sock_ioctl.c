/* ce que tout programme peut lire sur une prise : la configuration IP et la table des prises */
long sock_ioctl(int req, u64 arg)
{
    if (req == RESEAU_LIT_IP || req == RESEAU_LIT_ROUTE) return net_ioctl(req, arg);
    if (req != RESEAU_PRISE) return -ENOTTY;
    struct reseau_prise p;
    if (copyin(&p, arg, sizeof p)) return -EFAULT;
    int rang = p.rang;
    if (rang < 0 || rang >= NSOCK) return -ENOENT;
    struct sock *s = &socks[rang];
    memset(&p, 0, sizeof p);
    p.rang = rang;
    if (s->utilise) {
        p.domaine = s->domaine; p.type = s->type;
        p.etat = s->ecoute ? PRISE_ECOUTE : s->connecte ? PRISE_CONNECTEE : s->lie ? PRISE_LIEE : PRISE_OUVERTE;
        if (internet(s->domaine)) {
            const struct sockaddr_in *x = (const void *)s->adr, *y = (const void *)s->adr_pair;
            if (s->lie) p.adr_loc = cle(s->adr), p.port_loc = x->sin_port;
            if (s->connecte) p.adr_dist = cle(s->adr_pair), p.port_dist = y->sin_port;
        } else if (s->adr_n) {
            const struct sockaddr_un *x = (const void *)s->adr;
            for (int i = 0; i < 63 && i < (int)sizeof x->sun_path && x->sun_path[i]; i++) p.chemin[i] = x->sun_path[i];
        }
    }
    return copyout(arg, &p, sizeof p) ? -EFAULT : 0;
}
