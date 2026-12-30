/* netstat [-a] : les prises ouvertes (-a : aussi celles qui ecoutent ou attendent) ;
   netstat -i : les interfaces ; netstat -r : les routes */
#include <libc.h>
#include <reseau_dev.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

static void adresse(char *d, size_t n, unsigned a, unsigned short port)
{
    struct in_addr x = { a };
    if (port) snprintf(d, n, "%s:%u", inet_ntoa(x), ntohs(port));
    else snprintf(d, n, "%s:*", inet_ntoa(x));
}
/* AF_INET6 : le noyau ne connait que :: (0) et ::1 */
static void adresse6(char *d, size_t n, unsigned a, unsigned short port)
{
    if (port) snprintf(d, n, "[%s]:%u", a ? "::1" : "::", ntohs(port));
    else snprintf(d, n, "[%s]:*", a ? "::1" : "::");
}
static void route(unsigned dest, unsigned masque, unsigned via, const char *iface)
{
    char d[20], m[20], v[20];
    struct in_addr x = { dest }, y = { masque }, z = { via };
    strcpy(d, inet_ntoa(x)); strcpy(m, inet_ntoa(y)); strcpy(v, inet_ntoa(z));
    printf("%-16s %-16s %-16s %s\n", d, m, v, iface);
}
int main(int ac, char **av)
{
    int tout = ac == 2 && !strcmp(av[1], "-a"), inter = ac == 2 && !strcmp(av[1], "-i"), routes = ac == 2 && !strcmp(av[1], "-r");
    if (ac > 2 || (ac == 2 && !tout && !inter && !routes)) { dprintf(2, "usage: netstat [-a | -i | -r]\n"); return 2; }
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { perror("netstat"); return 1; }
    struct reseau_ip c = { 0 };
    if ((inter || routes) && syscall(SYS_ioctl, s, RESEAU_LIT_IP, (long)&c)) { perror("netstat"); return 1; }
    if (inter) {
        puts("lo    127.0.0.1");
        puts("lo    ::1");
        if (c.adresse) { struct in_addr x = { c.adresse }; printf("eth0  %s\n", inet_ntoa(x)); }
        return 0;
    }
    if (routes) {
        printf("%-16s %-16s %-16s %s\n", "destination", "masque", "passerelle", "interface");
        route(htonl(0x7f000000), htonl(0xff000000), 0, "lo");
        if (c.adresse) {
            route(c.adresse & c.masque, c.masque, 0, "eth0");
            if (c.passerelle) route(0, 0, c.passerelle, "eth0");
            struct reseau_route r = { 0 };
            for (r.rang = 0; !syscall(SYS_ioctl, s, RESEAU_LIT_ROUTE, (long)&r); r.rang++) route(r.dest, r.masque, r.via, "eth0");
        }
        return 0;
    }
    static const char *etats[] = { "", "ecoute", "connectee", "liee", "ouverte" };
    printf("%-5s %-22s %-22s %s\n", "type", "locale", "distante", "etat");
    for (int i = 0;; i++) {
        struct reseau_prise p = { .rang = i };
        if (syscall(SYS_ioctl, s, RESEAU_PRISE, (long)&p)) break;
        if (p.etat == PRISE_LIBRE || (!tout && p.etat != PRISE_CONNECTEE)) continue;
        const char *t = p.domaine == AF_UNIX ? "unix" : p.domaine == AF_INET6 ? (p.type == SOCK_STREAM ? "tcp6" : "udp6") : p.type == SOCK_STREAM ? "tcp" : "udp";
        char l[80] = "-", d[80] = "-";
        if (p.domaine != AF_UNIX) {
            void (*ecrit)(char *, size_t, unsigned, unsigned short) = p.domaine == AF_INET6 ? adresse6 : adresse;
            if (p.port_loc) ecrit(l, sizeof l, p.adr_loc, p.port_loc);
            if (p.port_dist) ecrit(d, sizeof d, p.adr_dist, p.port_dist);
            if (!p.port_loc && p.etat == PRISE_OUVERTE) continue;      /* dont la notre */
        } else if (p.chemin[0]) snprintf(l, sizeof l, "%s", p.chemin);
        printf("%-5s %-22s %-22s %s\n", t, l, d, etats[p.etat]);
    }
    return 0;
}
