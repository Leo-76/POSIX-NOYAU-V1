static int fait_mesg(int ac, char **av)
{
    char *t = ttyname(0); struct stat s;
    if (!t || stat(t, &s)) { dprintf(2, "mesg: pas de terminal\n"); return 2; }
    if (ac == 1) { puts(s.st_mode & (S_IWGRP | S_IWOTH) ? "is y" : "is n"); return s.st_mode & (S_IWGRP | S_IWOTH) ? 0 : 1; }
    mode_t m;
    if (!strcmp(av[1], "y")) m = s.st_mode | S_IWGRP;
    else if (!strcmp(av[1], "n")) m = s.st_mode & ~(S_IWGRP | S_IWOTH);
    else return usage("mesg [y|n]");
    if (chmod(t, m & 07777)) { echec("mesg"); return 2; }
    return *av[1] == 'y' ? 0 : 1;
}
