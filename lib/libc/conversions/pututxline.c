struct utmpx *pututxline(const struct utmpx *q)
{
    struct utmpx c = *q;
    int f = open(UTMPX, O_WRONLY | O_CREAT, 0644);        /* seul le proprietaire du fichier ecrit */
    if (f < 0) return NULL;
    close(f);
    endutxent();
    if (ut_ouvre() < 0) return NULL;
    off_t ou = getutxid(&c) ? lseek(ut_fd, -(off_t)sizeof ut, SEEK_CUR) : lseek(ut_fd, 0, SEEK_END);
    if (ou < 0 || write(ut_fd, &c, sizeof c) != sizeof c) return NULL;
    ut = c;
    return &ut;
}
