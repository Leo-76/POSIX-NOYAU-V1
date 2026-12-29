/* lockf [-ks] [-t secondes] fichier commande [argument...] : lance la commande pendant qu'un verrou
   exclusif est tenu sur le fichier. -t : attente maximale (0 : aucune) ; -k : garder le fichier ;
   -s : ne rien dire si le verrou est pris. Code 75 si le verrou n'est pas obtenu. */
#include "libc.h"

static volatile int expire;
static void sonne(int s) { expire = 1; }

static int usage(void)
{
    dprintf(2, "usage: lockf [-ks] [-t secondes] fichier commande [argument...]\n");
    return 64;
}

int main(int ac, char **av)
{
    int garder = 0, muet = 0, c;
    long delai = -1;
    while ((c = getopt(ac, av, "+kst:")) != -1) {
        if (c == 'k') garder = 1;
        else if (c == 's') muet = 1;
        else if (c == 't') {
            char *f;
            delai = strtol(optarg, &f, 10);
            if (*f || f == optarg || delai < 0) return usage();
        } else return usage();
    }
    if (ac - optind < 2) return usage();
    const char *fichier = av[optind];
    struct sigaction a = { .sa_handler = sonne };
    sigaction(SIGALRM, &a, NULL);
    if (delai > 0) alarm(delai);
    int fd;
    for (;;) {
        fd = open(fichier, O_WRONLY | O_CREAT, 0666);
        if (fd < 0) { perror(fichier); return 73; }
        fcntl(fd, F_SETFD, FD_CLOEXEC);
        struct flock v = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
        if (fcntl(fd, delai ? F_SETLKW : F_SETLK, &v)) {
            if (errno == EINTR && !expire) { close(fd); continue; }
            if (errno == EINTR || errno == EAGAIN || errno == EACCES) {
                if (!muet) dprintf(2, "lockf: %s : deja verrouille\n", fichier);
                return 75;
            }
            perror("lockf");
            return 71;
        }
        /* le fichier a pu etre retire par le detenteur precedent : verrouiller celui qui porte le nom */
        struct stat o, n;
        if (!fstat(fd, &o) && !stat(fichier, &n) && o.st_ino == n.st_ino && o.st_dev == n.st_dev) break;
        close(fd);
    }
    alarm(0);
    pid_t fils = fork();
    if (fils < 0) { perror("lockf"); return 71; }
    if (!fils) {
        signal(SIGALRM, SIG_DFL);
        execvp(av[optind + 1], av + optind + 1);
        perror(av[optind + 1]);
        _exit(127);
    }
    signal(SIGINT, SIG_IGN); signal(SIGQUIT, SIG_IGN);
    int e = 0;
    while (waitpid(fils, &e, 0) < 0 && errno == EINTR) { }
    if (!garder) unlink(fichier);
    return WIFEXITED(e) ? WEXITSTATUS(e) : 128 + WTERMSIG(e);
}
