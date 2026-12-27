ssize_t readv(int f, const struct iovec *v, int n)
{
    ssize_t t = taille_vecteur(v, n);
    if (t < 0) return -1;
    char *b = malloc(t ? t : 1);
    if (!b) EN_ERREUR(ENOMEM);
    ssize_t r = read(f, b, t), reste = r;
    for (int i = 0; i < n && reste > 0; i++) {
        size_t l = (size_t)reste < v[i].iov_len ? (size_t)reste : v[i].iov_len;
        memcpy(v[i].iov_base, b + (r - reste), l); reste -= l;
    }
    int e = errno; free(b); errno = e;
    return r;
}
