/* nc [-u] [-w secondes] adresse port ; nc -l [-u] [-w secondes] port
   Relie l'entree et la sortie a une connexion TCP (ou a des datagrammes UDP avec -u).
   -w : s'arrete apres ce silence (5 s par defaut en UDP). */
#include <libc.h>
#include <reseau_ip.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>

static int usage(void)
{
    dprintf(2, "usage: nc [-u] [-w s] adresse port | nc -l [-u] [-w s] port\n");
    return 2;
}
static int tout_ecrire(int fd, const char *t, ssize_t n)
{
    while (n > 0) {
        ssize_t k = write(fd, t, n);
        if (k <= 0) return -1;
        t += k; n -= k;
    }
    return 0;
}
int main(int ac, char **av)
{
    int ecoute = 0, udp = 0, delai = -1, i = 1;
    for (; i < ac && av[i][0] == '-'; i++) {
        if (!strcmp(av[i], "-l")) ecoute = 1;
        else if (!strcmp(av[i], "-u")) udp = 1;
        else if (!strcmp(av[i], "-w") && i + 1 < ac) delai = atoi(av[++i]) * 1000;
        else return usage();
    }
    if (ac - i != (ecoute ? 1 : 2)) return usage();
    if (udp && delai < 0) delai = 5000;
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(atoi(av[ac - 1]));
    if (!ecoute && ip_lit(av[i], (uint8_t *)&a.sin_addr)) return usage();
    int s = socket(AF_INET, udp ? SOCK_DGRAM : SOCK_STREAM, 0);
    if (s < 0) { perror("nc"); return 1; }
    signal(SIGPIPE, SIG_IGN);
    char t[2048];
    if (ecoute) {
        if (bind(s, (struct sockaddr *)&a, sizeof a)) { perror("nc: bind"); return 1; }
        if (udp) {                              /* le premier datagramme designe le correspondant */
            struct sockaddr_in d;
            socklen_t l = sizeof d;
            ssize_t n = recvfrom(s, t, sizeof t, 0, (struct sockaddr *)&d, &l);
            if (n < 0 || connect(s, (struct sockaddr *)&d, l)) { perror("nc"); return 1; }
            tout_ecrire(1, t, n);
        } else {
            int c;
            if (listen(s, 1) || (c = accept(s, NULL, NULL)) < 0) { perror("nc: accept"); return 1; }
            close(s);
            s = c;
        }
    } else if (connect(s, (struct sockaddr *)&a, sizeof a)) { perror("nc: connect"); return 1; }
    struct pollfd p[2] = { { 0, POLLIN, 0 }, { s, POLLIN, 0 } };
    for (;;) {
        int r = poll(p, 2, delai);
        if (r < 0 && errno != EINTR) { perror("nc: poll"); return 1; }
        if (!r) return 0;
        if (p[0].revents) {
            ssize_t n = read(0, t, udp ? 1024 : (ssize_t)sizeof t);
            if (n > 0 && !tout_ecrire(s, t, n)) continue;
            p[0].fd = -1;                       /* fin de l'entree : on le dit au correspondant */
            if (!udp) shutdown(s, SHUT_WR);
        }
        if (p[1].revents) {
            ssize_t n = read(s, t, sizeof t);
            if (n < 0) { perror("nc"); return 1; }
            if (!n && !udp) return 0;
            tout_ecrire(1, t, n);
        }
    }
}
