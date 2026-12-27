int shm_open(const char *nom, int drapeaux, mode_t mode)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/shm", nom, c);
    if (!e && (drapeaux & O_ACCMODE) != O_RDONLY && (drapeaux & O_ACCMODE) != O_RDWR) e = EINVAL;
    if (e) { errno = e; return -1; }
    return open(c, drapeaux | O_CLOEXEC, mode);
}
