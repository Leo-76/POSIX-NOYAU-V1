/* ---------- entrees-sorties dispersees : un seul appel, donc insecable comme write ---------- */
static ssize_t taille_vecteur(const struct iovec *v, int n)
{
    if (n <= 0 || n > IOV_MAX) EN_ERREUR(EINVAL);
    size_t t = 0;
    for (int i = 0; i < n; i++) {
        if (v[i].iov_len > (size_t)SSIZE_MAX - t) EN_ERREUR(EINVAL);
        t += v[i].iov_len;
    }
    return t;
}
ssize_t writev(int f, const struct iovec *v, int n)
{
    ssize_t t = taille_vecteur(v, n);
    if (t < 0) return -1;
    char *b = malloc(t ? t : 1), *p = b;
    if (!b) EN_ERREUR(ENOMEM);
    for (int i = 0; i < n; i++) memcpy(p, v[i].iov_base, v[i].iov_len), p += v[i].iov_len;
    ssize_t r = write(f, b, t);
    int e = errno; free(b); errno = e;
    return r;
}
