/* whois [-h serveur] [-p port] nom : interroge un annuaire whois (port 43, serveur whois.iana.org
   par defaut). La reponse est ecrite telle quelle, sans suivre les renvois. */
#include <libc.h>
#include <netdb.h>
#include <sys/socket.h>

int main(int ac, char **av)
{
    const char *serveur = "whois.iana.org", *port = "43";
    int c;
    while ((c = getopt(ac, av, "h:p:")) != -1) {
        if (c == 'h') serveur = optarg;
        else if (c == 'p') port = optarg;
        else goto usage;
    }
    if (ac - optind != 1 || strpbrk(av[optind], "\r\n")) goto usage;
    struct addrinfo h = { 0 }, *r;
    h.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(serveur, port, &h, &r)) { dprintf(2, "whois: %s : serveur inconnu\n", serveur); return 1; }
    int fd = socket(r->ai_family, r->ai_socktype, r->ai_protocol);
    if (fd < 0 || connect(fd, r->ai_addr, r->ai_addrlen)) { perror(serveur); return 1; }
    char t[1024];
    int n = snprintf(t, sizeof t, "%s\r\n", av[optind]);
    if (n >= (int)sizeof t || write(fd, t, n) != n) { perror("whois"); return 1; }
    ssize_t k;
    while ((k = read(fd, t, sizeof t)) > 0) if (write(1, t, k) != k) return 1;
    close(fd);
    freeaddrinfo(r);
    return k < 0;
usage:
    dprintf(2, "usage: whois [-h serveur] [-p port] nom\n");
    return 2;
}
