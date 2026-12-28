/* open_wmemstream : d contient des wchar_t ; cap, len et pos comptent des caracteres */
static ssize_t ecrit_large(struct memoire *m, const void *s, size_t n)
{
    const unsigned char *o = s;
    wchar_t *d = (wchar_t *)m->d;
    if (m->pos + n + 1 > m->cap) {
        size_t cap = (m->pos + n + 1) * 2;
        if (!(d = realloc(d, cap * sizeof *d))) { errno = ENOMEM; return -1; }
        memset(d + m->cap, 0, (cap - m->cap) * sizeof *d);
        m->d = (char *)d; m->cap = cap;
    }
    for (size_t i = 0; i < n; i++) d[m->pos++] = o[i];
    if (m->pos > m->len) { m->len = m->pos; d[m->len] = 0; }
    mem_rend(m);
    return (ssize_t)n;
}
