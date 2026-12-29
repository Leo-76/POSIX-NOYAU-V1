int flock(int fd, int op) { return (int)A(flock, fd, op, 0, 0, 0); }
ssize_t copy_file_range(int de, off_t *pde, int vers, off_t *pvers, size_t n, unsigned int f)
{
    if (f) { errno = EINVAL; return -1; }
    return A(copy_file_range, de, pde, vers, pvers, n);
}
int close_range(unsigned int premier, unsigned int dernier, int f) { return (int)A(close_range, premier, dernier, f, 0, 0); }
/* par la libc : une boucle de lectures et d'ecritures */
ssize_t sendfile(int vers, int de, off_t *pos, size_t n)
{
    char t[1024];
    size_t fait = 0;
    off_t ici = pos ? *pos : lseek(de, 0, SEEK_CUR);
    if (ici < 0) return -1;
    while (fait < n) {
        ssize_t lu = pread(de, t, n - fait < sizeof t ? n - fait : sizeof t, ici);
        if (lu < 0 && !fait) return -1;
        if (lu <= 0) break;
        ssize_t ecrit = write(vers, t, lu);
        if (ecrit < 0 && !fait) return -1;
        if (ecrit <= 0) break;
        fait += ecrit; ici += ecrit;
        if (ecrit < lu) break;
    }
    if (pos) *pos = ici;
    else lseek(de, ici, SEEK_SET);
    return (ssize_t)fait;
}
/* par la libc : un pread ou pwrite par morceau, donc pas d'un seul tenant */
static ssize_t par_morceaux(int fd, const struct iovec *v, int n, off_t pos, int ecrit)
{
    ssize_t total = 0;
    if (n < 0 || n > IOV_MAX || pos < 0) { errno = EINVAL; return -1; }
    for (int i = 0; i < n; i++) {
        ssize_t r = ecrit ? pwrite(fd, v[i].iov_base, v[i].iov_len, pos) : pread(fd, v[i].iov_base, v[i].iov_len, pos);
        if (r < 0) return total ? total : -1;
        total += r; pos += r;
        if ((size_t)r < v[i].iov_len) break;
    }
    return total;
}
ssize_t preadv(int fd, const struct iovec *v, int n, off_t pos) { return par_morceaux(fd, v, n, pos, 0); }
ssize_t pwritev(int fd, const struct iovec *v, int n, off_t pos) { return par_morceaux(fd, v, n, pos, 1); }
