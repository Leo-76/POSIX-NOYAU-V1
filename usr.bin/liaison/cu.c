/* cu [-l ligne] [-s vitesse] : relie le terminal a une ligne serie. En debut de ligne : ~. quitte,
   ~!commande l'execute ici, ~~ envoie un ~. */
#include "liaison.h"
#include <serie.h>

int cmd_cu(int ac, char **av)
{
    const char *ligne = "/dev/tty01";
    int bauds = 9600, i = 1;
    for (; i + 1 < ac; i += 2) {
        if (!strcmp(av[i], "-l")) ligne = av[i + 1];
        else if (!strcmp(av[i], "-s")) bauds = atoi(av[i + 1]);
        else break;
    }
    if (i < ac) { dprintf(2, "usage: cu [-l ligne] [-s vitesse]\n"); return 2; }
    int fd = open(ligne, O_RDWR);
    if (fd < 0) { perror(ligne); return 1; }
    if (syscall(SYS_ioctl, fd, SERIE_VITESSE, bauds)) { perror("cu: vitesse"); return 1; }
    pid_t fils = fork();
    if (fils < 0) { perror("cu: fork"); return 1; }
    if (!fils) {                                        /* de la ligne vers l'ecran */
        char t[256];
        for (;;) {
            ssize_t n = read(fd, t, sizeof t);
            if (n <= 0 || tout_ecrire(1, t, n)) _exit(1);
        }
    }
    struct termios avant, brut;
    int tty = !tcgetattr(0, &avant);
    if (tty) {
        brut = avant;
        brut.c_lflag &= ~(ICANON | ECHO | ISIG | IEXTEN);
        brut.c_iflag &= ~(ICRNL | IXON);
        brut.c_cc[VMIN] = 1; brut.c_cc[VTIME] = 0;
        tcsetattr(0, TCSANOW, &brut);
    }
    dprintf(2, "Relie a %s (~. pour quitter)\r\n", ligne);
    char c, cmd[256];
    int debut = 1, tilde = 0, k = -1;                   /* k >= 0 : on lit une commande ~! */
    while (read(0, &c, 1) == 1) {
        if (k >= 0) {
            if (c != '\r' && c != '\n') { if (k < (int)sizeof cmd - 1) cmd[k++] = c, tout_ecrire(2, &c, 1); continue; }
            cmd[k] = 0; k = -1; debut = 1;
            if (tty) tcsetattr(0, TCSANOW, &avant);
            dprintf(2, "\n");
            pid_t p = fork();
            if (!p) { execl("/bin/sh", "sh", "-c", cmd, (char *)0); _exit(127); }
            if (p > 0) waitpid(p, NULL, 0);
            if (tty) tcsetattr(0, TCSANOW, &brut);
            continue;
        }
        if (tilde) {
            tilde = 0;
            if (c == '.') break;
            if (c == '!') { k = 0; tout_ecrire(2, "~!", 2); continue; }
            if (c != '~') tout_ecrire(fd, "~", 1);
        } else if (debut && c == '~') { tilde = 1; continue; }
        debut = c == '\r' || c == '\n';
        if (tout_ecrire(fd, &c, 1)) { perror("cu"); break; }
    }
    if (!tty) sleep(1);                                 /* laisser arriver la reponse */
    kill(fils, SIGKILL);
    waitpid(fils, NULL, 0);
    if (tty) tcsetattr(0, TCSANOW, &avant);
    dprintf(2, "\nDeconnecte\n");
    return 0;
}
