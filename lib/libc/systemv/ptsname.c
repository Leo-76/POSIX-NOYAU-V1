char *ptsname(int fd)
{
    static char nom[16];
    int e = ptsname_r(fd, nom, sizeof nom);
    if (e) { errno = e; return NULL; }
    return nom;
}
