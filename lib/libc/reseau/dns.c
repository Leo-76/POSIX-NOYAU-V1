/* client DNS minimal (questions A et PTR par UDP) pour le serveur de /etc/resolv.conf */
static unsigned dns_serveur(void)
{
    FILE *f = fopen("/etc/resolv.conf", "r");
    if (!f) return 0;
    char l[256];
    unsigned a = 0;
    while (!a && fgets(l, sizeof l, f)) {
        if (strncmp(l, "nameserver", 10) || (l[10] != ' ' && l[10] != '\t')) continue;
        char *p = l + 10 + strspn(l + 10, " \t");
        p[strcspn(p, " \t\r\n#")] = 0;
        if (!lit4(p, (unsigned char *)&a, 0)) a = 0;
    }
    fclose(f);
    return a;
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
/* envoie la question et attend la reponse ; rend sa longueur, ou un code EAI_ negatif */
static int dns_demande(unsigned serveur, const char *nom, int type, unsigned char *rep, int cap, int *debut)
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
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return EAI_SYSTEM;
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = serveur;
    int r = EAI_AGAIN;
    for (int essai = 0; essai < 2 && r == EAI_AGAIN; essai++) {
        if (sendto(s, q, k, 0, (struct sockaddr *)&a, sizeof a) != k) break;
        struct pollfd p = { s, POLLIN, 0 };
        while (poll(&p, 1, 2000) > 0) {
            struct sockaddr_in de;
            socklen_t ld = sizeof de;
            int n = recvfrom(s, rep, cap, 0, (struct sockaddr *)&de, &ld);
            if (n < 0) break;
            /* seule la reponse du serveur a cette question compte */
            if (n < k || de.sin_addr.s_addr != serveur || de.sin_port != a.sin_port || rep[0] != q[0] || rep[1] != q[1]
                || !(rep[2] & 0x80) || rep[4] || rep[5] != 1 || memcmp(rep + 12, q + 12, k - 12)) continue;
            int code = rep[3] & 15;
            r = !code ? n : code == 3 ? EAI_NONAME : code == 2 ? EAI_AGAIN : EAI_FAIL;
            *debut = k;
            break;
        }
    }
    close(s);
    return r;
}
/* parcourt les reponses : adresses A (au plus max) ou premier nom PTR ; rend le nombre trouve ou un EAI_ */
static int dns_cherche(const char *nom, int type, unsigned *adr, int max, char *texte, int cap)
{
    unsigned serveur = dns_serveur();
    if (!serveur) return EAI_NONAME;
    unsigned char m[512];
    int p, n = dns_demande(serveur, nom, type, m, sizeof m, &p);
    if (n < 0) return n;
    int reponses = m[6] << 8 | m[7], trouve = 0;
    for (int i = 0; i < reponses && trouve < max; i++) {
        if (!(p = dns_saute(m, n, p)) || p + 10 > n) break;
        int t = m[p] << 8 | m[p + 1], l = m[p + 8] << 8 | m[p + 9];
        p += 10;
        if (p + l > n) break;
        if (t == type && type == 1 && l == 4) memcpy(&adr[trouve++], m + p, 4);
        else if (t == type && type == 12 && !dns_nom(m, n, p, texte, cap)) trouve++;
        p += l;
    }
    return trouve ? trouve : EAI_NONAME;
}
