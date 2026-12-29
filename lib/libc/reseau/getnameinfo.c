int getnameinfo(const struct sockaddr *sa, socklen_t n, char *hote, socklen_t nh, char *serv, socklen_t ns, int fl)
{
    if (fl & ~(NI_NUMERICHOST | NI_NUMERICSERV | NI_NOFQDN | NI_NAMEREQD | NI_DGRAM | NI_NUMERICSCOPE)) return EAI_BADFLAGS;
    int f = sa->sa_family;
    const void *a; int port, lg;
    if (f == AF_INET && n >= sizeof(struct sockaddr_in)) { const struct sockaddr_in *s = (const void *)sa; a = &s->sin_addr; port = s->sin_port; lg = 4; }
    else if (f == AF_INET6 && n >= sizeof(struct sockaddr_in6)) { const struct sockaddr_in6 *s = (const void *)sa; a = &s->sin6_addr; port = s->sin6_port; lg = 16; }
    else return EAI_FAMILY;
    if (hote && nh) {
        char t[256] = "";
        struct hostent *h;
        if (!(fl & NI_NUMERICHOST)) {
            sethostent(1);
            while ((h = gethostent())) if (h->h_addrtype == f && !memcmp(h->h_addr_list[0], a, lg)) { snprintf(t, sizeof t, "%s", h->h_name); break; }
            endhostent();
            if (*t && fl & NI_NOFQDN) t[strcspn(t, ".")] = 0;
        }
        if (!*t && f == AF_INET && !(fl & NI_NUMERICHOST)) {
            const unsigned char *o = a;
            char inverse[40];
            snprintf(inverse, sizeof inverse, "%u.%u.%u.%u.in-addr.arpa", o[3], o[2], o[1], o[0]);
            if (dns_cherche(inverse, 12, NULL, 1, t, sizeof t, NULL, 0) < 0) *t = 0;
            else if (fl & NI_NOFQDN) t[strcspn(t, ".")] = 0;
        }
        if (!*t) { if (fl & NI_NAMEREQD) return EAI_NONAME; inet_ntop(f, a, t, sizeof t); }
        if (strlen(t) >= nh) return EAI_OVERFLOW;
        strcpy(hote, t);
    }
    if (serv && ns) {
        struct servent *s = fl & NI_NUMERICSERV ? NULL : getservbyport(port, fl & NI_DGRAM ? "udp" : "tcp");
        int r = s ? snprintf(serv, ns, "%s", s->s_name) : snprintf(serv, ns, "%u", ntohs(port));
        if (r >= (int)ns) return EAI_OVERFLOW;
    }
    return 0;
}
