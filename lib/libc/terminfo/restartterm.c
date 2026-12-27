int restartterm(char *nom, int fd, int *erreur)
{
    struct termios t;
    int a = !tcgetattr(fd, &t), r = setupterm(nom, fd, erreur);       /* le mode du terminal est conserve */
    if (a) tcsetattr(fd, TCSADRAIN, &t);
    return r;
}
