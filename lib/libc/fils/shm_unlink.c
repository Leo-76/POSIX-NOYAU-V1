int shm_unlink(const char *nom)
{
    char c[PATH_MAX]; int e = __nom_objet("/dev/shm", nom, c);
    if (e) { errno = e == EINVAL ? ENOENT : e; return -1; }
    return __retire_objet(c);
}
