/* host nom | adresse : ce que savent /etc/hosts et le serveur de noms de /etc/resolv.conf */
#include <libc.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main(int ac, char **av)
{
    if (ac != 2) { dprintf(2, "usage: host nom | adresse\n"); return 2; }
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    if (inet_pton(AF_INET, av[1], &a.sin_addr) == 1) {
        char nom[NI_MAXHOST];
        int r = getnameinfo((struct sockaddr *)&a, sizeof a, nom, sizeof nom, NULL, 0, NI_NAMEREQD);
        if (r) { dprintf(2, "host: %s : %s\n", av[1], gai_strerror(r)); return 1; }
        printf("%s se nomme %s\n", av[1], nom);
        return 0;
    }
    struct addrinfo voulu = { 0 }, *l, *p;
    voulu.ai_family = AF_INET; voulu.ai_socktype = SOCK_STREAM;
    int r = getaddrinfo(av[1], NULL, &voulu, &l);
    if (r) { dprintf(2, "host: %s : %s\n", av[1], gai_strerror(r)); return 1; }
    for (p = l; p; p = p->ai_next) {
        char t[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &((struct sockaddr_in *)p->ai_addr)->sin_addr, t, sizeof t);
        printf("%s a l'adresse %s\n", av[1], t);
    }
    freeaddrinfo(l);
    return 0;
}
