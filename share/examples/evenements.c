/* evenements : epoll surveille plusieurs tubes. epoll vient de Linux, ce n'est pas un appel de POSIX ;
   ce systeme en offre sa propre version. */
#include <stdio.h>
#include <sys/epoll.h>
#include <sys/wait.h>
#include <unistd.h>

enum { TUBES = 3 };

int main(void)
{
    int t[TUBES][2], ouverts = TUBES, total = 0;
    int ep = epoll_create1(0);
    if (ep < 0) { perror("epoll_create1"); return 1; }
    for (int i = 0; i < TUBES; i++) {
        if (pipe(t[i])) { perror("pipe"); return 1; }
        pid_t fils = fork();
        if (fils < 0) { perror("fork"); return 1; }
        if (!fils) {
            char c = (char)(i + 1);
            _exit(write(t[i][1], &c, 1) != 1);
        }
        close(t[i][1]);
        struct epoll_event e = { 0 };
        e.events = EPOLLIN;
        e.data.fd = t[i][0];
        if (epoll_ctl(ep, EPOLL_CTL_ADD, t[i][0], &e)) { perror("epoll_ctl"); return 1; }
    }
    while (ouverts) {
        struct epoll_event e[TUBES];
        int n = epoll_wait(ep, e, TUBES, 5000);
        if (n <= 0) { perror("epoll_wait"); return 1; }
        for (int i = 0; i < n; i++) {
            char c;
            if (read(e[i].data.fd, &c, 1) == 1) total += c;
            else {
                epoll_ctl(ep, EPOLL_CTL_DEL, e[i].data.fd, &e[i]);
                close(e[i].data.fd);
                ouverts--;
            }
        }
    }
    while (wait(NULL) > 0) {}
    printf("%d tubes servis, total %d\n", TUBES, total);
    return total != 6;
}
