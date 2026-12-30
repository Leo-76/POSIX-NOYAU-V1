/* attente : surveiller deux tubes avec poll, puis attendre avec un delai avec select */
#include <poll.h>
#include <stdio.h>
#include <sys/select.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int a[2], b[2], ouverts = 2;
    if (pipe(a) || pipe(b)) { perror("pipe"); return 1; }
    pid_t fils = fork();
    if (fils < 0) { perror("fork"); return 1; }
    if (!fils) {
        close(a[0]);
        close(b[0]);
        if (write(a[1], "premier", 7) < 0) _exit(1);
        close(a[1]);
        sleep(1);
        if (write(b[1], "second", 6) < 0) _exit(1);
        _exit(0);
    }
    close(a[1]);
    close(b[1]);
    struct pollfd p[2] = { { a[0], POLLIN, 0 }, { b[0], POLLIN, 0 } };
    while (ouverts) {
        if (poll(p, 2, 5000) <= 0) { perror("poll"); return 1; }
        for (int i = 0; i < 2; i++) {
            char t[64];
            if (!p[i].revents) continue;
            ssize_t n = read(p[i].fd, t, sizeof t);
            if (n > 0) printf("tube %d : %.*s\n", i + 1, (int)n, t);
            else { close(p[i].fd); p[i].fd = -1; ouverts--; }     /* poll ignore -1 */
        }
    }
    waitpid(fils, NULL, 0);
    int c[2];
    if (pipe(c)) { perror("pipe"); return 1; }
    fd_set lecture;
    struct timeval delai = { 0, 200000 };
    FD_ZERO(&lecture);
    FD_SET(c[0], &lecture);
    int n = select(c[0] + 1, &lecture, NULL, NULL, &delai);
    printf("select sur un tube vide : %d pret\n", n);
    return n != 0;
}
