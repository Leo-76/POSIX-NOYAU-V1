/* pour select et poll : 1 lisible, 2 ecrivable, 4 raccroche, 8 erreur */
int sock_poll(struct sock *s)
{
    int r = 0;
    if (s->ecoute) return s->natt ? 1 : 0;
    if (s->lu != s->ecrit || s->fin || s->ferme_l || s->erreur) r |= 1;
    if (s->erreur) r |= 8 | 2;
    if (s->tcp) {
        if (s->connecte && tcp_ecrivable(s)) r |= 2;
        if (s->fin) r |= 4;
    } else if (a_connexion(s)) {
        if (!s->connecte) r |= 4 | 2;
        else if (s->fin) r |= 4 | 2;
        else if (s->ferme_e || (s->pair && place(s->pair))) r |= 2;
    } else if (!s->pair || place(s->pair) > 512) r |= 2;
    return r;
}
