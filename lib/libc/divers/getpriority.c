/* ---------- priorites et systemes de fichiers ---------- */
int getpriority(int genre, id_t qui)
{
    int r = syscall(SYS_getpriority, genre, qui, 0);
    return r < 0 ? -1 : (errno = 0, r - NZERO);       /* -1 est aussi une valeur : errno la distingue */
}
