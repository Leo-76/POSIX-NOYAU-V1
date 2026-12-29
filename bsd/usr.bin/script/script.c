/* script [-aq] [fichier [commande [argument...]]] : lance la commande (ou le shell) dans un
   pseudo-terminal et copie tout ce qu'elle affiche dans le fichier (typescript). -a : ajoute. */
#include "libc.h"
#include <poll.h>
#include <stdlib.h>

static struct termios avant;
static int restaurer;

static void rends(void) { if (restaurer) tcsetattr(0, TCSAFLUSH, &avant), restaurer = 0; }
static void sortir(int s) { rends(); _exit(128 + s); }

static void note(int fd, const char *quoi)
{
    time_t t = time(NULL);
    dprintf(fd, "%s %s", quoi, ctime(&t));
}

int main(int ac, char **av)
{
    int ajoute = 0, muet = 0, c;
    while ((c = getopt(ac, av, "+aq")) != -1) {
        if (c == 'a') ajoute = 1;
        else if (c == 'q') muet = 1;
        else { dprintf(2, "usage: script [-aq] [fichier [commande [argument...]]]\n"); return 1; }
    }
    const char *fichier = optind < ac ? av[optind++] : "typescript";
    int f = open(fichier, O_WRONLY | O_CREAT | (ajoute ? O_APPEND : O_TRUNC), 0644);
    if (f < 0) { perror(fichier); return 1; }
    int m = posix_openpt(O_RDWR | O_NOCTTY);
    const char *esclave = m >= 0 && !grantpt(m) && !unlockpt(m) ? ptsname(m) : NULL;
    if (!esclave) { perror("script"); return 1; }
    int terminal = !tcgetattr(0, &avant);
    struct winsize w = { 24, 80, 0, 0 };
    if (terminal) tcgetwinsize(0, &w);
    if (!muet) printf("script : debut, copie dans %s\n", fichier), note(f, "script : debut le");
    fflush(stdout);
    pid_t fils = fork();
    if (fils < 0) { perror("script"); return 1; }
    if (!fils) {
        close(m); close(f);
        setsid();
        int e = open(esclave, O_RDWR);
        if (e < 0) _exit(126);
        if (terminal) tcsetattr(e, TCSANOW, &avant);
        tcsetwinsize(e, &w);
        dup2(e, 0); dup2(e, 1); dup2(e, 2);
        if (e > 2) close(e);
        if (optind < ac) execvp(av[optind], av + optind);
        else {
            const char *sh = getenv("SHELL");
            if (!sh || !*sh) sh = "/bin/sh";
            execl(sh, sh, "-i", (char *)0);
        }
        perror("script");
        _exit(127);
    }
    if (terminal) {
        struct termios brut = avant;
        brut.c_iflag &= ~(ICRNL | IXON);
        brut.c_oflag &= ~OPOST;
        brut.c_lflag &= ~(ICANON | ECHO | ISIG);
        brut.c_cc[VMIN] = 1; brut.c_cc[VTIME] = 0;
        restaurer = 1;
        signal(SIGTERM, sortir); signal(SIGHUP, sortir);
        tcsetattr(0, TCSANOW, &brut);
    }
    struct pollfd p[2] = { { m, POLLIN, 0 }, { 0, POLLIN, 0 } };
    int statut = 0, fini = 0;
    char t[512];
    for (;;) {
        int n = poll(p, 2, 50);
        if (n > 0 && (p[1].revents & (POLLIN | POLLHUP))) {
            ssize_t k = read(0, t, sizeof t);
            if (k > 0) write(m, t, k);
            else {                                  /* fin de l'entree : la transmettre comme Ctrl-D */
                struct termios s;
                if (!tcgetattr(m, &s)) write(m, &s.c_cc[VEOF], 1);
                p[1].fd = -1;
            }
        }
        ssize_t k = 0;
        if (n > 0 && (p[0].revents & (POLLIN | POLLHUP))) {
            k = read(m, t, sizeof t);
            if (k > 0) write(1, t, k), write(f, t, k);
            else p[0].fd = -1;
        }
        if (!fini && waitpid(fils, &statut, WNOHANG) == fils) fini = 1;
        if (fini && k <= 0 && n <= 0) break;         /* commande finie et plus rien a copier */
        if (fini && p[0].fd < 0) break;
    }
    rends();
    if (!muet) note(f, "\nscript : fin le"), printf("\nscript : fin, copie dans %s\n", fichier);
    return WIFEXITED(statut) ? WEXITSTATUS(statut) : 128 + WTERMSIG(statut);
}
