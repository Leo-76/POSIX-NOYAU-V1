int getaddrinfo(const char *noeud, const char *service, const struct addrinfo *voulu, struct addrinfo **res)
{
    struct addrinfo rien = { 0 }, *tete = NULL, **fin = &tete;
    if (!voulu) voulu = &rien;
    int fl = voulu->ai_flags, type = voulu->ai_socktype;
    if (fl & ~(AI_PASSIVE | AI_CANONNAME | AI_NUMERICHOST | AI_V4MAPPED | AI_ALL | AI_ADDRCONFIG | AI_NUMERICSERV) || (fl & AI_CANONNAME && !noeud)) return EAI_BADFLAGS;
    int fam = voulu->ai_family, v4 = fam != AF_INET6, v6 = fam != AF_INET;
    if (fam != AF_UNSPEC && fam != AF_INET && fam != AF_INET6) return EAI_FAMILY;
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
    struct { int famille; unsigned char o[16]; } adr[8] = { 0 };
    int na = 0;
    char canon[256] = "";
    unsigned char lu[16];
    if (!noeud) {
        if (v4) {
            unsigned a = htonl(fl & AI_PASSIVE ? INADDR_ANY : INADDR_LOOPBACK);
            adr[na].famille = AF_INET; memcpy(adr[na++].o, &a, 4);
        }
        if (v6) { adr[na].famille = AF_INET6; memcpy(adr[na++].o, fl & AI_PASSIVE ? &in6addr_any : &in6addr_loopback, 16); }
    } else if (lit4(noeud, lu, 1)) {
        if (!v4) return EAI_NONAME;
        adr[0].famille = AF_INET; memcpy(adr[0].o, lu, 4); na = 1;
        snprintf(canon, sizeof canon, "%s", noeud);
    } else if (lit6(noeud, lu)) {
        if (!v6) return EAI_NONAME;
        adr[0].famille = AF_INET6; memcpy(adr[0].o, lu, 16); na = 1;
        snprintf(canon, sizeof canon, "%s", noeud);
    } else {
        if (fl & AI_NUMERICHOST) return EAI_NONAME;
        struct hostent *h;
        sethostent(1);
        while (na < 8 && (h = gethostent())) {
            if (h->h_addrtype == AF_INET ? !v4 : !v6) continue;
            int vu = !strcmp(h->h_name, noeud);
            for (char **a = h->h_aliases; *a; a++) vu |= !strcmp(*a, noeud);
            if (!vu) continue;
            if (!na) snprintf(canon, sizeof canon, "%s", h->h_name);
            adr[na].famille = h->h_addrtype; memcpy(adr[na++].o, h->h_addr_list[0], h->h_length);
        }
        endhostent();
        if (!na) {                                  /* inconnu de /etc/hosts : le serveur de noms (A seul) */
            if (!v4) return EAI_NONAME;
            unsigned a[8];
            int r = dns_cherche(noeud, 1, a, 8, NULL, 0, canon, sizeof canon);
            if (r < 0) return r;
            for (; na < r; na++) adr[na].famille = AF_INET, memcpy(adr[na].o, &a[na], 4);
        }
    }
    for (int i = 0; i < na; i++) for (int k = 0; k < 2; k++) if (bon[k]) {
        int t = k ? SOCK_DGRAM : SOCK_STREAM, p = k ? IPPROTO_UDP : IPPROTO_TCP;
        if (voulu->ai_protocol && voulu->ai_protocol != p) continue;
        int e = ajoute(&fin, adr[i].famille, adr[i].o, port[k], t, p, fl & AI_CANONNAME && !tete ? canon : NULL);
        if (e) { freeaddrinfo(tete); return e; }
    }
    if (!tete) return EAI_SERVICE;
    *res = tete;
    return 0;
}
