static int fait_logname(void)
{
    char *n = getlogin();
    if (!n) { dprintf(2, "logname: pas de nom de connexion\n"); return 1; }
    puts(n);
    return 0;
}
