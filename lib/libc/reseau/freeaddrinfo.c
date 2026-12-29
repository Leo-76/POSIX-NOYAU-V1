/* ---------- getaddrinfo : IPv4, et IPv6 pour la boucle locale ---------- */
static int ajoute(struct addrinfo ***fin, int famille, const unsigned char *o, int port, int type, int proto, const char *canon)
{
    struct { struct addrinfo i; union { struct sockaddr_in v4; struct sockaddr_in6 v6; } s; char nom[256]; } *m = calloc(1, sizeof *m);
    if (!m) return EAI_MEMORY;
    if (famille == AF_INET) {
        m->s.v4.sin_family = AF_INET; m->s.v4.sin_port = port; memcpy(&m->s.v4.sin_addr, o, 4);
        m->i.ai_addrlen = sizeof m->s.v4;
    } else {
        m->s.v6.sin6_family = AF_INET6; m->s.v6.sin6_port = port; memcpy(&m->s.v6.sin6_addr, o, 16);
        m->i.ai_addrlen = sizeof m->s.v6;
    }
    m->i.ai_family = famille; m->i.ai_socktype = type; m->i.ai_protocol = proto;
    m->i.ai_addr = (struct sockaddr *)&m->s;
    if (canon) { snprintf(m->nom, sizeof m->nom, "%s", canon); m->i.ai_canonname = m->nom; }
    **fin = &m->i; *fin = &m->i.ai_next;
    return 0;
}
void freeaddrinfo(struct addrinfo *a) { while (a) { struct addrinfo *s = a->ai_next; free(a); a = s; } }
