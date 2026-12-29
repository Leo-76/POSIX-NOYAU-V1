/* getty terminal : prend un terminal, le remet en mode ordinaire, demande un nom et passe la main a login */
#include <libc.h>
#include <sys/utsname.h>

int main(int ac, char **av)
{
    if (ac != 2) { dprintf(2, "usage: getty terminal   (console, pts/0 ...)\n"); return 2; }
    if (geteuid()) { dprintf(2, "getty: reserve a root\n"); return 1; }
    char chemin[64];
    snprintf(chemin, sizeof chemin, "%s%s", av[1][0] == '/' ? "" : "/dev/", av[1]);
    setsid();                                  /* echoue sans consequence si l'on mene deja la session */
    signal(SIGTTOU, SIG_IGN);
    int fd = open(chemin, O_RDWR);
    if (fd < 0 || !isatty(fd)) { dprintf(2, "getty: %s : pas un terminal utilisable\n", chemin); return 1; }
    for (int i = 0; i < 3; i++) if (fd != i) dup2(fd, i);
    if (fd > 2) close(fd);
    tcsetpgrp(0, getpgrp());
    signal(SIGTTOU, SIG_DFL);
    struct termios t;
    if (!tcgetattr(0, &t)) {
        t.c_iflag |= ICRNL;
        t.c_oflag |= OPOST | ONLCR;
        t.c_lflag |= ISIG | ICANON | ECHO | ECHOE | ECHOK;
        tcsetattr(0, TCSAFLUSH, &t);
    }
    struct utsname u;
    uname(&u);
    char nom[64];
    size_t n = 0;
    while (!n) {
        dprintf(1, "\n%s (%s)\nlogin : ", u.nodename, av[1]);
        char c;
        ssize_t k;
        while ((k = read(0, &c, 1)) == 1 && c != '\n') if (n + 1 < sizeof nom) nom[n++] = c;
        if (k != 1) return 1;
    }
    nom[n] = 0;
    if (nom[0] == '-') return 1;
    execl("/bin/login", "login", nom, (char *)0);
    perror("getty: login");
    return 1;
}
