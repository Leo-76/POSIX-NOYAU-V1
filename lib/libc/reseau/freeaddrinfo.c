/* ---------- getaddrinfo : IPv4 seulement, les prises IPv6 n'existent pas ici ---------- */
static int ajoute(struct addrinfo ***fin, unsigned a, int port, int type, int proto, const char *canon)
{
    struct { struct addrinfo i; struct sockaddr_in s; char nom[256]; } *m = calloc(1, sizeof *m);
    if (!m) return EAI_MEMORY;
    m->s.sin_family = AF_INET; m->s.sin_port = port; m->s.sin_addr.s_addr = a;
    m->i.ai_family = AF_INET; m->i.ai_socktype = type; m->i.ai_protocol = proto;
    m->i.ai_addrlen = sizeof m->s; m->i.ai_addr = (struct sockaddr *)&m->s;
    if (canon) { snprintf(m->nom, sizeof m->nom, "%s", canon); m->i.ai_canonname = m->nom; }
    **fin = &m->i; *fin = &m->i.ai_next;
    return 0;
}
void freeaddrinfo(struct addrinfo *a) { while (a) { struct addrinfo *s = a->ai_next; free(a); a = s; } }
