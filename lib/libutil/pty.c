#include <libutil.h>
#include <stdlib.h>

int openpty(int *maitre, int *esclave, char *nom, const struct termios *mode, const struct winsize *taille)
{
    char chemin[32];
    int e = -1, m = posix_openpt(O_RDWR | O_NOCTTY);
    if (m < 0) return -1;
    if (grantpt(m) || unlockpt(m)) goto echec;
    int code = ptsname_r(m, chemin, sizeof chemin);
    if (code) { errno = code; goto echec; }
    if ((e = open(chemin, O_RDWR | O_NOCTTY)) < 0) goto echec;
    if ((mode && tcsetattr(e, TCSANOW, mode)) || (taille && tcsetwinsize(e, taille))) goto echec;
    *maitre = m;
    *esclave = e;
    if (nom) strcpy(nom, chemin);
    return 0;
echec:
    code = errno;
    if (e >= 0) close(e);
    close(m);
    errno = code;
    return -1;
}

/* nouvelle session dont fd devient le terminal de controle et les trois flux standard.
   Le noyau n'attribue le terminal qu'a l'ouverture : on rouvre donc l'esclave apres setsid. */
int login_tty(int fd)
{
    char chemin[32];
    int code = ttyname_r(fd, chemin, sizeof chemin);
    if (code) { errno = code; return -1; }
    if (getsid(0) != getpid() && setsid() < 0) return -1;
    int t = open(chemin, O_RDWR);
    if (t < 0) return -1;
    for (int i = 0; i <= 2; i++)
        if (dup2(t, i) < 0) return -1;
    if (t > 2) close(t);
    if (fd > 2 && fd != t) close(fd);
    return 0;
}

pid_t forkpty(int *maitre, char *nom, const struct termios *mode, const struct winsize *taille)
{
    int m, e;
    if (openpty(&m, &e, nom, mode, taille)) return -1;
    pid_t fils = fork();
    if (fils < 0) {
        int code = errno;
        close(m);
        close(e);
        errno = code;
        return -1;
    }
    if (!fils) {
        close(m);
        if (login_tty(e)) _exit(1);
        return 0;
    }
    close(e);
    *maitre = m;
    return fils;
}
