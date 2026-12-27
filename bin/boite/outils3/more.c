/* page par page sur un terminal (espace : page ; Entree : ligne ; q : quitter), sinon copie */
static int fait_more(int ac, char **av)
{
    int i = 1;
    for (; i < ac && av[i][0] == '-' && av[i][1]; i++) ;
    int clavier = isatty(1) ? open("/dev/tty", O_RDONLY) : -1, reste = 23;
    char *l = NULL; size_t cap = 0;
    struct termios avant, brut;
    do {
        FILE *f = ouvre(i < ac ? av[i] : NULL);
        while (f && ligne_de(f, &l, &cap)) {
            if (clavier >= 0 && !reste) {
                char c = 'q';
                dprintf(2, "--More--");
                tcgetattr(clavier, &avant); brut = avant; brut.c_lflag &= ~(ICANON | ECHO); brut.c_cc[VMIN] = 1; brut.c_cc[VTIME] = 0;
                tcsetattr(clavier, TCSANOW, &brut);
                if (read(clavier, &c, 1) != 1) c = 'q';
                tcsetattr(clavier, TCSANOW, &avant);
                dprintf(2, "\r        \r");
                if (c == 'q') return erreur;
                reste = c == '\n' || c == '\r' ? 1 : 23;
            }
            puts(l); fflush(stdout); reste--;
        }
        ferme(f);
    } while (++i < ac);
    return erreur;
}
