/* reseau : un serveur et un client TCP sur la boucle locale ; le noyau choisit le port */
#include <arpa/inet.h>
#include <ctype.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    struct sockaddr_in a = { 0 };
    socklen_t l = sizeof a;
    char t[64];
    ssize_t n;
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 1) || getsockname(s, (struct sockaddr *)&a, &l)) { perror("serveur"); return 1; }
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        close(s);
        int c = socket(AF_INET, SOCK_STREAM, 0);
        if (c < 0 || connect(c, (struct sockaddr *)&a, sizeof a)) { perror("client"); _exit(1); }
        if (send(c, "bonjour", 7, 0) != 7) _exit(1);
        shutdown(c, SHUT_WR);
        while ((n = recv(c, t, sizeof t, 0)) > 0) printf("le client recoit %.*s\n", (int)n, t);
        fflush(stdout);
        _exit(n < 0);
    }
    int c = accept(s, NULL, NULL);
    if (c < 0) { perror("accept"); return 1; }
    while ((n = recv(c, t, sizeof t, 0)) > 0) {
        for (ssize_t i = 0; i < n; i++) t[i] = toupper((unsigned char)t[i]);
        if (send(c, t, n, 0) != n) { perror("send"); return 1; }
    }
    close(c);
    close(s);
    int etat;
    waitpid(fils, &etat, 0);
    return !(WIFEXITED(etat) && !WEXITSTATUS(etat));
}
