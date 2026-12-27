static int fait_tty(int ac, char **av)
{
    int muet = ac > 1 && !strcmp(av[1], "-s"), oui = isatty(0);
    if (!muet) puts(oui ? ttyname(0) : "not a tty");
    return !oui;
}
