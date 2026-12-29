/* client DNS (questions A et PTR) pour les serveurs de /etc/resolv.conf : UDP, puis TCP si la reponse est
   marquee tronquee ; domaines de recherche ; un petit cache propre a chaque processus, borne par le TTL */
#define DNS_SERVEURS 3
#define DNS_DOMAINES 6
#define DNS_REPONSE 4096
#define DNS_ADRESSES 8
#define DNS_CACHE 16
#define DNS_TRONQUEE (-1000)

struct dns_conf {
    unsigned serveur[DNS_SERVEURS];
    char domaine[DNS_DOMAINES][128];
    int ns, nd, ndots, delai, essais;
};
static int dns_option(const char *mot, const char *nom, int defaut, int bas, int haut)
{
    size_t n = strlen(nom);
    if (strncmp(mot, nom, n) || mot[n] != ':') return defaut;
    int v = atoi(mot + n + 1);
    return v < bas ? bas : v > haut ? haut : v;
}
static void dns_config(struct dns_conf *c)
{
    memset(c, 0, sizeof *c);
    c->ndots = 1; c->delai = 2; c->essais = 2;
    FILE *f = fopen("/etc/resolv.conf", "r");
    if (!f) return;
    char l[512];
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "#;\r\n")] = 0;
        char *reste, *cle = strtok_r(l, " \t", &reste), *m;
        if (!cle) continue;
        if (!strcmp(cle, "nameserver")) {
            unsigned a;
            if ((m = strtok_r(NULL, " \t", &reste)) && c->ns < DNS_SERVEURS && lit4(m, (unsigned char *)&a, 0) && a) c->serveur[c->ns++] = a;
        } else if (!strcmp(cle, "search") || !strcmp(cle, "domain")) {
            c->nd = 0;                                    /* la derniere ligne l'emporte */
            while (c->nd < DNS_DOMAINES && (m = strtok_r(NULL, " \t", &reste))) {
                if (strlen(m) < sizeof c->domaine[0]) strcpy(c->domaine[c->nd++], m);
                if (*cle == 'd') break;
            }
        } else if (!strcmp(cle, "options"))
            while ((m = strtok_r(NULL, " \t", &reste))) {
                c->ndots = dns_option(m, "ndots", c->ndots, 0, 15);
                c->delai = dns_option(m, "timeout", c->delai, 1, 10);
                c->essais = dns_option(m, "attempts", c->essais, 1, 5);
            }
    }
    fclose(f);
}
/* saute un nom ; rend la position suivante, ou 0 s'il deborde */
static int dns_saute(const unsigned char *m, int n, int p)
{
    while (p < n) {
        if (!m[p]) return p + 1;
        if (m[p] >= 0xc0) return p + 2 <= n ? p + 2 : 0;
        p += m[p] + 1;
    }
    return 0;
}
/* recopie un nom, compression comprise ; 0 si correct */
static int dns_nom(const unsigned char *m, int n, int p, char *d, int cap)
{
    int sauts = 0, k = 0;
    while (p < n && m[p]) {
        if (m[p] >= 0xc0) {
            if (p + 1 >= n || ++sauts > 16) return -1;
            p = (m[p] & 0x3f) << 8 | m[p + 1];
            continue;
        }
        int l = m[p++];
        if (l > 63 || p + l > n || k + l + 2 > cap) return -1;
        if (k) d[k++] = '.';
        for (int i = 0; i < l; i++) {
            unsigned char c = m[p++];
            if (c <= ' ' || c > '~' || c == '.') return -1;
            d[k++] = c;
        }
    }
    d[k] = 0;
    return p < n && k ? 0 : -1;
}
/* la reponse repond-elle a la question q (k octets) ? rend n, un code EAI_, DNS_TRONQUEE, ou 0 (a ignorer) */
static int dns_verdict(const unsigned char *q, int k, const unsigned char *rep, int n)
{
    if (n < k || rep[0] != q[0] || rep[1] != q[1] || !(rep[2] & 0x80) || rep[4] || rep[5] != 1 || memcmp(rep + 12, q + 12, k - 12)) return 0;
    if (rep[2] & 2) return DNS_TRONQUEE;
    int code = rep[3] & 15;
    return !code ? n : code == 3 ? EAI_NONAME : code == 2 ? EAI_AGAIN : EAI_FAIL;
}
static struct sockaddr_in dns_adresse(unsigned serveur)
{
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = serveur;
    return a;
}
static int dns_udp(unsigned serveur, const unsigned char *q, int k, unsigned char *rep, int delai)
{
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return EAI_SYSTEM;
    struct sockaddr_in a = dns_adresse(serveur), de;
    int r = EAI_AGAIN;
    if (sendto(s, q, k, 0, (struct sockaddr *)&a, sizeof a) == k) {
        struct pollfd p = { s, POLLIN, 0 };
        while (poll(&p, 1, delai * 1000) > 0) {
            socklen_t ld = sizeof de;
            int n = recvfrom(s, rep, DNS_REPONSE, 0, (struct sockaddr *)&de, &ld);
            if (n < 0) break;
            /* seule la reponse du serveur a cette question compte */
            if (de.sin_addr.s_addr != serveur || de.sin_port != a.sin_port) continue;
            int v = dns_verdict(q, k, rep, n);
            if (v) { r = v; break; }
        }
    }
    close(s);
    return r;
}
static int dns_lit_tout(int s, unsigned char *d, int n)
{
    for (int fait = 0, k; fait < n; fait += k)
        if ((k = recv(s, d + fait, n - fait, 0)) <= 0) return 0;
    return 1;
}
/* en TCP, chaque message est precede de sa longueur sur deux octets */
static int dns_tcp(unsigned serveur, const unsigned char *q, int k, unsigned char *rep, int delai)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return EAI_SYSTEM;
    struct sockaddr_in a = dns_adresse(serveur);
    struct timeval t = { delai, 0 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
    unsigned char m[302], l[2];
    m[0] = k >> 8; m[1] = k; memcpy(m + 2, q, k);
    int r = EAI_AGAIN;
    if (!connect(s, (struct sockaddr *)&a, sizeof a) && send(s, m, k + 2, MSG_NOSIGNAL) == k + 2 && dns_lit_tout(s, l, 2)) {
        int n = l[0] << 8 | l[1];
        if (n >= 12 && n <= DNS_REPONSE && dns_lit_tout(s, rep, n)) {
            int v = dns_verdict(q, k, rep, n);
            r = v == DNS_TRONQUEE || !v ? EAI_FAIL : v;
        } else if (n > DNS_REPONSE) r = EAI_FAIL;
    }
    close(s);
    return r;
}
/* pose la question aux serveurs, chacun son tour ; rend la longueur de la reponse ou un code EAI_ */
static int dns_demande(const struct dns_conf *c, const char *nom, int type, unsigned char *rep, int *debut)
{
    unsigned char q[300];
    static unsigned short suite;
    unsigned short id;
    if (getentropy(&id, sizeof id)) id = (unsigned short)(time(NULL) * 31 + getpid() * 257);
    id ^= ++suite;
    memset(q, 0, 12);
    q[0] = id >> 8; q[1] = id; q[2] = 1; q[5] = 1;          /* recursion demandee, une question */
    int k = 12;
    while (*nom) {
        size_t l = strcspn(nom, ".");
        if (!l || l > 63 || k + l + 6 > sizeof q || k + l > 12 + 253) return EAI_NONAME;
        q[k++] = l;
        memcpy(q + k, nom, l);
        k += l; nom += l;
        if (*nom == '.') nom++;
    }
    q[k++] = 0; q[k++] = 0; q[k++] = type; q[k++] = 0; q[k++] = 1;
    *debut = k;
    int r = EAI_AGAIN;
    for (int essai = 0; essai < c->essais; essai++)
        for (int i = 0; i < c->ns; i++) {
            int v = dns_udp(c->serveur[i], q, k, rep, c->delai);
            if (v == DNS_TRONQUEE) v = dns_tcp(c->serveur[i], q, k, rep, c->delai);
            if (v > 0 || v == EAI_NONAME) return v;      /* reponse qui fait foi */
            r = v;
        }
    return r;
}
static struct dns_entree {
    char nom[254], texte[254];
    unsigned serveur[DNS_SERVEURS], adr[DNS_ADRESSES];
    int type, resultat;
    time_t fin;
} dns_cache[DNS_CACHE];
static pthread_mutex_t dns_verrou = PTHREAD_MUTEX_INITIALIZER;
static time_t dns_horloge(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec;
}
static struct dns_entree *dns_trouve(const struct dns_conf *c, const char *nom, int type)
{
    time_t t = dns_horloge();
    for (int i = 0; i < DNS_CACHE; i++) {
        struct dns_entree *e = &dns_cache[i];
        if (e->fin > t && e->type == type && !strcasecmp(e->nom, nom) && !memcmp(e->serveur, c->serveur, sizeof e->serveur)) return e;
    }
    return NULL;
}
static void dns_retient(const struct dns_conf *c, const char *nom, int type, const struct dns_entree *neuve, unsigned ttl)
{
    if (!ttl || strlen(nom) >= sizeof neuve->nom) return;
    struct dns_entree *e = &dns_cache[0];
    for (int i = 1; i < DNS_CACHE; i++) if (dns_cache[i].fin < e->fin) e = &dns_cache[i];     /* la plus proche de sa fin */
    *e = *neuve;
    strcpy(e->nom, nom);
    memcpy(e->serveur, c->serveur, sizeof e->serveur);
    e->type = type;
    e->fin = dns_horloge() + (ttl > 3600 ? 3600 : ttl);
}
/* un nom complet : adresses A ou premier nom PTR ; e->resultat : nombre trouve ou EAI_ */
static void dns_un(const struct dns_conf *c, const char *nom, int type, struct dns_entree *e)
{
    pthread_mutex_lock(&dns_verrou);
    struct dns_entree *vu = dns_trouve(c, nom, type);
    if (vu) *e = *vu;
    pthread_mutex_unlock(&dns_verrou);
    if (vu) return;
    memset(e, 0, sizeof *e);
    unsigned char m[DNS_REPONSE];
    int p, n = dns_demande(c, nom, type, m, &p);
    unsigned ttl = 0xffffffffu;
    if (n < 0) e->resultat = n;
    else {
        int reponses = m[6] << 8 | m[7], trouve = 0;
        for (int i = 0; i < reponses && trouve < (type == 1 ? DNS_ADRESSES : 1); i++) {
            if (!(p = dns_saute(m, n, p)) || p + 10 > n) break;
            int t = m[p] << 8 | m[p + 1], l = m[p + 8] << 8 | m[p + 9];
            unsigned duree = (unsigned)m[p + 4] << 24 | m[p + 5] << 16 | m[p + 6] << 8 | m[p + 7];
            p += 10;
            if (p + l > n) break;
            if (duree < ttl) ttl = duree;
            if (t == type && type == 1 && l == 4) memcpy(&e->adr[trouve++], m + p, 4);
            else if (t == type && type == 12 && !dns_nom(m, n, p, e->texte, sizeof e->texte)) trouve++;
            p += l;
        }
        e->resultat = trouve ? trouve : EAI_NONAME;
    }
    /* l'absence d'un nom est retenue peu de temps ; les pannes ne le sont pas */
    if (e->resultat == EAI_NONAME) ttl = 30;
    else if (e->resultat < 0) ttl = 0;
    pthread_mutex_lock(&dns_verrou);
    dns_retient(c, nom, type, e, ttl);
    pthread_mutex_unlock(&dns_verrou);
}
/* parcourt les candidats (domaines de recherche pour les adresses) ; canon recoit le nom qui a repondu */
static int dns_cherche(const char *nom, int type, unsigned *adr, int max, char *texte, int cap, char *canon, size_t nc)
{
    struct dns_conf c;
    dns_config(&c);
    size_t n = strlen(nom);
    char base[254];
    if (!c.ns || !n || n >= sizeof base) return EAI_NONAME;
    strcpy(base, nom);
    int absolu = base[n - 1] == '.', points = 0;
    if (absolu) base[n - 1] = 0;
    for (const char *s = base; *s; s++) points += *s == '.';
    int nd = absolu || type != 1 ? 0 : c.nd, seul_avant = points >= c.ndots, r = EAI_NONAME;
    for (int i = 0; i <= nd; i++) {
        int d = seul_avant ? i - 1 : i;                  /* -1 ou nd : le nom tel quel */
        char essai[400];
        if (d < 0 || d >= nd) snprintf(essai, sizeof essai, "%s", base);
        else snprintf(essai, sizeof essai, "%s.%s", base, c.domaine[d]);
        struct dns_entree e;
        dns_un(&c, essai, type, &e);
        r = e.resultat;
        if (r > 0) {
            if (r > max) r = max;
            if (adr) memcpy(adr, e.adr, r * sizeof *adr);
            if (texte) {
                if ((int)strlen(e.texte) >= cap) return EAI_OVERFLOW;
                strcpy(texte, e.texte);
            }
            if (canon) snprintf(canon, nc, "%s", essai);
            return r;
        }
        if (r != EAI_NONAME) break;
    }
    return r;
}
