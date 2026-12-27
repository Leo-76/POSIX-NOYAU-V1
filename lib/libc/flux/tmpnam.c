char *tmpnam(char *d)
{
    static char interne[L_tmpnam]; static int n;
    if (!d) d = interne;
    do snprintf(d, L_tmpnam, "/tmp/t%d.%d", (int)getpid(), n++); while (!access(d, F_OK));
    return d;
}
