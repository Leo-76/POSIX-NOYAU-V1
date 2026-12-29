/* flock [-s|-x] [-n] fichier commande [argument...] */
#include "libc.h"
#include <sys/file.h>

int main(int ac, char **av)
{
    int i = 1, op = LOCK_EX, sans_attendre = 0;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) {
        if (!strcmp(av[i], "--")) { i++; break; }
        if (!strcmp(av[i], "-s")) op = LOCK_SH;
        else if (!strcmp(av[i], "-x")) op = LOCK_EX;
        else if (!strcmp(av[i], "-n")) sans_attendre = LOCK_NB;
        else break;
    }
    if (i + 1 >= ac || av[i][0] == '-') { fprintf(stderr, "usage: flock [-s|-x] [-n] fichier commande [argument...]\n"); return 1; }
    int fd = open(av[i], O_RDONLY | O_CREAT, 0666);
    if (fd < 0) { perror(av[i]); return 1; }
    if (flock(fd, op | sans_attendre)) { if (errno != EWOULDBLOCK) perror(av[i]); return 1; }
    pid_t p = fork();
    if (p < 0) { perror("flock"); return 1; }
    if (!p) { close(fd); execvp(av[i + 1], av + i + 1); perror(av[i + 1]); _exit(127); }
    int etat = 0;
    while (waitpid(p, &etat, 0) < 0 && errno == EINTR) { }
    return WIFEXITED(etat) ? WEXITSTATUS(etat) : 128 + WTERMSIG(etat);
}
