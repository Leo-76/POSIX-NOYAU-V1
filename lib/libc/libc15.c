/* prises, adresses et bases de noms (hotes, services, protocoles, reseaux) */
#include <libc.h>
#include <posix.h>
#include <netdb.h>
#include <net/if.h>
#include <sys/socket.h>

/* les appels a quatre, cinq ou six arguments */
static long appel6(long n, long a, long b, long c, long d, long e, long f)
{
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e, r9 __asm__("r9") = f;
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "memory");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
#define A(n, a, b, c, d, e, f) appel6(SYS_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f))
#define BLOQUANT(type, appel) __entre_point(); type r_ = (appel); __sort_point(); return r_

int socket(int d, int t, int p) { return A(socket, d, t, p, 0, 0, 0); }
int socketpair(int d, int t, int p, int f[2]) { return A(socketpair, d, t, p, f, 0, 0); }
int bind(int s, const struct sockaddr *a, socklen_t n) { return A(bind, s, a, n, 0, 0, 0); }
int listen(int s, int n) { return A(listen, s, n, 0, 0, 0, 0); }
int accept(int s, struct sockaddr *a, socklen_t *n) { BLOQUANT(int, A(accept, s, a, n, 0, 0, 0)); }
int accept4(int s, struct sockaddr *a, socklen_t *n, int f) { BLOQUANT(int, A(accept4, s, a, n, f, 0, 0)); }
int connect(int s, const struct sockaddr *a, socklen_t n) { BLOQUANT(int, A(connect, s, a, n, 0, 0, 0)); }
ssize_t sendto(int s, const void *b, size_t n, int f, const struct sockaddr *a, socklen_t l) { BLOQUANT(ssize_t, A(sendto, s, b, n, f, a, l)); }
ssize_t send(int s, const void *b, size_t n, int f) { return sendto(s, b, n, f, NULL, 0); }
ssize_t recvfrom(int s, void *b, size_t n, int f, struct sockaddr *a, socklen_t *l) { BLOQUANT(ssize_t, A(recvfrom, s, b, n, f, a, l)); }
ssize_t recv(int s, void *b, size_t n, int f) { return recvfrom(s, b, n, f, NULL, NULL); }
ssize_t sendmsg(int s, const struct msghdr *m, int f) { BLOQUANT(ssize_t, A(sendmsg, s, m, f, 0, 0, 0)); }
ssize_t recvmsg(int s, struct msghdr *m, int f) { BLOQUANT(ssize_t, A(recvmsg, s, m, f, 0, 0, 0)); }
int shutdown(int s, int h) { return A(shutdown, s, h, 0, 0, 0, 0); }
int getsockname(int s, struct sockaddr *a, socklen_t *n) { return A(getsockname, s, a, n, 0, 0, 0); }
int getpeername(int s, struct sockaddr *a, socklen_t *n) { return A(getpeername, s, a, n, 0, 0, 0); }
int setsockopt(int s, int n, int o, const void *v, socklen_t l) { return A(setsockopt, s, n, o, v, l, 0); }
int getsockopt(int s, int n, int o, void *v, socklen_t *l) { return A(getsockopt, s, n, o, v, l, 0); }
/* pas de donnees hors bande : on n'est jamais a la marque */
int sockatmark(int s)
{
    int t; socklen_t n = sizeof t;
    return getsockopt(s, SOL_SOCKET, SO_TYPE, &t, &n) ? -1 : 0;
}

/* ---------- ordre des octets et adresses ---------- */
unsigned short htons(unsigned short v) { return (unsigned short)(v << 8 | v >> 8); }
unsigned short ntohs(unsigned short v) { return htons(v); }
unsigned htonl(unsigned v) { return __builtin_bswap32(v); }
unsigned ntohl(unsigned v) { return __builtin_bswap32(v); }
const struct in6_addr in6addr_any = IN6ADDR_ANY_INIT, in6addr_loopback = IN6ADDR_LOOPBACK_INIT;

/* a.b.c.d ; "souple" admet aussi les formes courtes, l'octal et l'hexadecimal */
static int lit4(const char *s, unsigned char *r, int souple)
{
    unsigned long v[4];
    int n = 0;
    for (;;) {
        char *f;
        if (!isdigit(*s)) return 0;
        if (!souple && *s == '0' && isdigit(s[1])) return 0;
        v[n] = strtoul(s, &f, souple ? 0 : 10);
        s = f; n++;
        if (*s != '.' || n == 4) break;
        s++;
    }
    if (*s || (!souple && n != 4)) return 0;
    for (int i = 0; i < n - 1; i++) if (v[i] > 255) return 0;
    unsigned long dernier = v[n - 1];
    if (n > 1 && dernier >> (8 * (5 - n))) return 0;
    if (dernier > 0xffffffffUL) return 0;
    unsigned a = dernier;
    for (int i = 0; i < n - 1; i++) a |= (unsigned)v[i] << (24 - 8 * i);
    a = htonl(a);
    memcpy(r, &a, 4);
    return 1;
}
static int lit6(const char *s, unsigned char *r)
{
    unsigned short g[8];
    int n = 0, trou = -1;
    if (*s == ':') { if (s[1] != ':') return 0; s += 2; trou = 0; }
    while (*s) {
        unsigned v = 0; int k = 0;
        const char *debut = s;
        while (isxdigit(*s) && k < 5) v = v * 16 + (isdigit(*s) ? *s - '0' : (*s | 32) - 'a' + 10), s++, k++;
        if (*s == '.' && n <= 6) {                       /* fin ecrite comme une adresse IPv4 */
            unsigned char q[4];
            if (!lit4(debut, q, 0)) return 0;
            g[n++] = q[0] << 8 | q[1]; g[n++] = q[2] << 8 | q[3];
            break;
        }
        if (!k || k > 4 || n >= 8) return 0;
        g[n++] = v;
        if (!*s) break;
        if (*s++ != ':') return 0;
        if (*s == ':') { if (trou >= 0) return 0; trou = n; s++; }
        else if (!*s) return 0;
    }
    if (trou < 0 ? n != 8 : n >= 8) return 0;
    memset(r, 0, 16);
    for (int i = 0; i < n; i++) {
        int k = trou >= 0 && i >= trou ? 8 - n + i : i;
        r[2 * k] = g[i] >> 8; r[2 * k + 1] = g[i] & 255;
    }
    return 1;
}
int inet_pton(int f, const char *s, void *d)
{
    unsigned char r[16];
    if (f == AF_INET) { if (!lit4(s, r, 0)) return 0; memcpy(d, r, 4); return 1; }
    if (f == AF_INET6) { if (!lit6(s, r)) return 0; memcpy(d, r, 16); return 1; }
    errno = EAFNOSUPPORT;
    return -1;
}
const char *inet_ntop(int f, const void *a, char *d, socklen_t n)
{
    const unsigned char *o = a;
    char t[64];
    if (f == AF_INET) snprintf(t, sizeof t, "%d.%d.%d.%d", o[0], o[1], o[2], o[3]);
    else if (f == AF_INET6) {
        unsigned g[8];
        for (int i = 0; i < 8; i++) g[i] = o[2 * i] << 8 | o[2 * i + 1];
        int debut = -1, lg = 1;                          /* la plus longue suite de zeros devient "::" */
        for (int i = 0; i < 8; ) {
            int j = i;
            while (j < 8 && !g[j]) j++;
            if (j - i > lg) debut = i, lg = j - i;
            i = j > i ? j : i + 1;
        }
        int mappe = debut == 0 && lg == 5 && g[5] == 0xffff, p = 0;
        for (int i = 0; i < (mappe ? 6 : 8); ) {
            if (i == debut) { p += snprintf(t + p, sizeof t - p, "::"); i += lg; continue; }
            p += snprintf(t + p, sizeof t - p, "%s%x", p && t[p - 1] != ':' ? ":" : "", g[i]);
            i++;
        }
        if (mappe) snprintf(t + p, sizeof t - p, ":%d.%d.%d.%d", o[12], o[13], o[14], o[15]);
    } else { errno = EAFNOSUPPORT; return NULL; }
    if (strlen(t) >= n) { errno = ENOSPC; return NULL; }
    strcpy(d, t);
    return d;
}
in_addr_t inet_addr(const char *s) { unsigned a; return lit4(s, (unsigned char *)&a, 1) ? a : INADDR_NONE; }
char *inet_ntoa(struct in_addr a) { static char b[16]; inet_ntop(AF_INET, &a, b, sizeof b); return b; }

/* ---------- interfaces : la boucle locale seulement ---------- */
unsigned if_nametoindex(const char *n) { if (!strcmp(n, "lo")) return 1; errno = ENODEV; return 0; }
char *if_indextoname(unsigned i, char *n) { if (i != 1) { errno = ENXIO; return NULL; } strcpy(n, "lo"); return n; }
struct if_nameindex *if_nameindex(void)
{
    static char lo[] = "lo";
    struct if_nameindex *t = calloc(2, sizeof *t);
    if (t) t[0].if_index = 1, t[0].if_name = lo;
    return t;
}
void if_freenameindex(struct if_nameindex *t) { free(t); }

/* ---------- bases : une entree par ligne, des mots separes par des blancs ---------- */
struct base { const char *chemin; FILE *f; int reste; char ligne[256], *mot[16]; int n; };
static struct base hotes = { .chemin = "/etc/hosts" }, reseaux = { .chemin = "/etc/networks" }, protocoles = { .chemin = "/etc/protocols" }, services = { .chemin = "/etc/services" };
static void ouvre(struct base *b, int reste) { if (b->f) rewind(b->f); else b->f = fopen(b->chemin, "r"); b->reste = reste; }
static void ferme(struct base *b) { if (b->f) fclose(b->f); b->f = NULL; b->reste = 0; }
static int suivant(struct base *b)
{
    if (!b->f && !(b->f = fopen(b->chemin, "r"))) return 0;
    while (fgets(b->ligne, sizeof b->ligne, b->f)) {
        b->ligne[strcspn(b->ligne, "#\n")] = 0;
        b->n = 0;
        for (char *p = b->ligne; b->n < 15; ) {
            p += strspn(p, " \t");
            if (!*p) break;
            b->mot[b->n++] = p;
            p += strcspn(p, " \t");
            if (*p) *p++ = 0;
        }
        b->mot[b->n] = NULL;
        if (b->n >= 2) return 1;
    }
    return 0;
}
static void fin_recherche(struct base *b) { if (!b->reste) ferme(b); else if (b->f) rewind(b->f); }
static int porte(struct base *b, int alias, const char *nom, int principal)
{
    if (!strcmp(b->mot[principal], nom)) return 1;
    for (int i = alias; i < b->n; i++) if (!strcmp(b->mot[i], nom)) return 1;
    return 0;
}

void sethostent(int r) { ouvre(&hotes, r); }
void endhostent(void) { ferme(&hotes); }
struct hostent *gethostent(void)
{
    static struct hostent h;
    static unsigned char a[16];
    static char *adr[2] = { (char *)a };
    while (suivant(&hotes)) {
        int f = strchr(hotes.mot[0], ':') ? AF_INET6 : AF_INET;
        if (inet_pton(f, hotes.mot[0], a) != 1) continue;
        h.h_name = hotes.mot[1]; h.h_aliases = hotes.mot + 2; h.h_addrtype = f; h.h_length = f == AF_INET ? 4 : 16; h.h_addr_list = adr;
        return &h;
    }
    return NULL;
}
void setnetent(int r) { ouvre(&reseaux, r); }
void endnetent(void) { ferme(&reseaux); }
struct netent *getnetent(void)
{
    static struct netent e;
    if (!suivant(&reseaux)) return NULL;
    unsigned v = 0;
    for (const char *p = reseaux.mot[1]; *p; ) { char *f; v = v << 8 | strtoul(p, &f, 10); if (*f != '.') break; p = f + 1; }
    e.n_name = reseaux.mot[0]; e.n_aliases = reseaux.mot + 2; e.n_addrtype = AF_INET; e.n_net = v;
    return &e;
}
struct netent *getnetbyname(const char *n)
{
    struct netent *e;
    ouvre(&reseaux, reseaux.reste);
    while ((e = getnetent()) && !porte(&reseaux, 2, n, 0)) { }
    if (!e) fin_recherche(&reseaux);
    return e;
}
struct netent *getnetbyaddr(unsigned a, int f)
{
    struct netent *e;
    ouvre(&reseaux, reseaux.reste);
    while ((e = getnetent()) && !(e->n_net == a && e->n_addrtype == f)) { }
    if (!e) fin_recherche(&reseaux);
    return e;
}
void setprotoent(int r) { ouvre(&protocoles, r); }
void endprotoent(void) { ferme(&protocoles); }
struct protoent *getprotoent(void)
{
    static struct protoent e;
    if (!suivant(&protocoles)) return NULL;
    e.p_name = protocoles.mot[0]; e.p_proto = atoi(protocoles.mot[1]); e.p_aliases = protocoles.mot + 2;
    return &e;
}
struct protoent *getprotobyname(const char *n)
{
    struct protoent *e;
    ouvre(&protocoles, protocoles.reste);
    while ((e = getprotoent()) && !porte(&protocoles, 2, n, 0)) { }
    if (!e) fin_recherche(&protocoles);
    return e;
}
struct protoent *getprotobynumber(int n)
{
    struct protoent *e;
    ouvre(&protocoles, protocoles.reste);
    while ((e = getprotoent()) && e->p_proto != n) { }
    if (!e) fin_recherche(&protocoles);
    return e;
}
void setservent(int r) { ouvre(&services, r); }
void endservent(void) { ferme(&services); }
struct servent *getservent(void)
{
    static struct servent e;
    while (suivant(&services)) {
        char *p = strchr(services.mot[1], '/');
        if (!p) continue;
        *p = 0;
        e.s_name = services.mot[0]; e.s_port = htons(atoi(services.mot[1])); e.s_proto = p + 1; e.s_aliases = services.mot + 2;
        return &e;
    }
    return NULL;
}
struct servent *getservbyname(const char *n, const char *proto)
{
    struct servent *e;
    ouvre(&services, services.reste);
    while ((e = getservent()) && !(porte(&services, 2, n, 0) && (!proto || !strcmp(proto, e->s_proto)))) { }
    if (!e) fin_recherche(&services);
    return e;
}
struct servent *getservbyport(int port, const char *proto)
{
    struct servent *e;
    ouvre(&services, services.reste);
    while ((e = getservent()) && !(e->s_port == port && (!proto || !strcmp(proto, e->s_proto)))) { }
    if (!e) fin_recherche(&services);
    return e;
}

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
        if (!na) return EAI_NONAME;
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
const char *gai_strerror(int e)
{
    switch (e) {
    case EAI_BADFLAGS: return "drapeaux incorrects"; case EAI_NONAME: return "nom ou service inconnu"; case EAI_AGAIN: return "reessayer plus tard";
    case EAI_FAIL: return "echec definitif"; case EAI_FAMILY: return "famille d'adresses non geree"; case EAI_SOCKTYPE: return "type de prise non gere";
    case EAI_SERVICE: return "service inconnu pour ce type de prise"; case EAI_MEMORY: return "memoire insuffisante"; case EAI_SYSTEM: return "erreur du systeme";
    case EAI_OVERFLOW: return "tampon trop petit";
    }
    return e ? "erreur inconnue" : "ok";
}
