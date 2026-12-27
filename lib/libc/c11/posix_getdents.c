/* une entree par appel, au format posix_dent */
ssize_t posix_getdents(int fd, void *d, size_t n, int drapeaux)
{
    if (drapeaux) { errno = EINVAL; return -1; }
    struct dirent e;
    off_t ou = lseek(fd, 0, SEEK_CUR);
    long r = syscall(SYS_getdents, fd, (long)&e, sizeof e);
    if (r != sizeof e) return r < 0 ? -1 : 0;
    size_t l = (offsetof(struct posix_dent, d_name) + strlen(e.d_name) + 8) & ~7UL;
    if (l > n) { lseek(fd, ou, SEEK_SET); errno = EINVAL; return -1; }
    struct posix_dent *p = d;
    struct stat st;
    p->d_ino = e.d_ino; p->d_reclen = l;
    p->d_type = fstatat(fd, e.d_name, &st, AT_SYMLINK_NOFOLLOW) ? DT_UNKNOWN : (st.st_mode & S_IFMT) >> 12;
    strcpy(p->d_name, e.d_name);
    return l;
}
