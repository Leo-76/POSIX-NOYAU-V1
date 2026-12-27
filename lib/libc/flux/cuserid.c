char *cuserid(char *d)
{
    static char b[L_cuserid];
    struct passwd *p = getpwuid(geteuid());
    if (!d) d = b;
    if (!p) { *d = 0; return NULL; }
    strncpy(d, p->pw_name, L_cuserid - 1); d[L_cuserid - 1] = 0;
    return d;
}
