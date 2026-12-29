int getaddrinfo(const char *noeud, const char *service, const struct addrinfo *voulu, struct addrinfo **res)
{
    struct addrinfo rien = { 0 }, *tete = NULL, **fin = &tete;
    if (!voulu) voulu = &rien;
    int fl = voulu->ai_flags, type = voulu->ai_socktype;
    if (fl & ~(AI_PASSIVE | AI_CANONNAME | AI_NUMERICHOST | AI_V4MAPPED | AI_ALL | AI_ADDRCONFIG | AI_NUMERICSERV) || (fl & AI_CANONNAME && !noeud)) return EAI_BADFLAGS;
    if (voulu->ai_family != AF_UNSPEC && voulu->ai_family != AF_INET) return EAI_FAMILY;
    if (type && type != SOCK_STREAM && type != SOCK_DGRAM) return EAI_SOCKTYPE;
    if (!noeud && !service) return EAI_NONAME;
    /* le port, pour chacun des deux genres de prise */
    int port[2] = { 0, 0 }, bon[2] = { !type || type == SOCK_STREAM, !type || type == SOCK_DGRAM };
    if (service) {
        char *f;
        long v = strtol(service, &f, 10);
        if (*service && !*f) {
            if (v < 0 || v > 65535) return EAI_SERVICE;
            port[0] = port[1] = htons(v);
        } else {
            if (fl & AI_NUMERICSERV) return EAI_NONAME;
            for (int k = 0; k < 2; k++) if (bon[k]) {
                struct servent *s = getservbyname(service, k ? "udp" : "tcp");
                if (s) port[k] = s->s_port; else bon[k] = 0;
            }
            if (!bon[0] && !bon[1]) return EAI_SERVICE;
        }
    }
    unsigned adr[8];
    int na = 0;
    char canon[256] = "";
    if (!noeud) adr[na++] = htonl(fl & AI_PASSIVE ? INADDR_ANY : INADDR_LOOPBACK);
    else if (lit4(noeud, (unsigned char *)&adr[0], 1)) na = 1, snprintf(canon, sizeof canon, "%s", noeud);
    else {
        if (fl & AI_NUMERICHOST) return EAI_NONAME;
        struct hostent *h;
        sethostent(1);
        while (na < 8 && (h = gethostent())) {
            if (h->h_addrtype != AF_INET) continue;
            int vu = !strcmp(h->h_name, noeud);
            for (char **a = h->h_aliases; *a; a++) vu |= !strcmp(*a, noeud);
            if (!vu) continue;
            if (!na) snprintf(canon, sizeof canon, "%s", h->h_name);
            memcpy(&adr[na++], h->h_addr_list[0], 4);
        }
        endhostent();
        if (!na) {                                  /* inconnu de /etc/hosts : le serveur de noms */
            int r = dns_cherche(noeud, 1, adr, 8, NULL, 0);
            if (r < 0) return r;
            na = r;
            snprintf(canon, sizeof canon, "%s", noeud);
        }
    }
    for (int i = 0; i < na; i++) for (int k = 0; k < 2; k++) if (bon[k]) {
        int t = k ? SOCK_DGRAM : SOCK_STREAM, p = k ? IPPROTO_UDP : IPPROTO_TCP;
        if (voulu->ai_protocol && voulu->ai_protocol != p) continue;
        int e = ajoute(&fin, adr[i], port[k], t, p, fl & AI_CANONNAME && !tete ? canon : NULL);
        if (e) { freeaddrinfo(tete); return e; }
    }
    if (!tete) return EAI_SERVICE;
    *res = tete;
    return 0;
}
