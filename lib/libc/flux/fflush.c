static ssize_t es_lit(FILE *f, void *d, size_t n)
{
    struct memoire *m = f->m;
    if (!m) return read(f->fd, d, n);
    size_t k = m->pos < m->len ? m->len - m->pos : 0;
    if (k > n) k = n;
    memcpy(d, m->d + m->pos, k); m->pos += k;
    return (ssize_t)k;
}
static void mem_rend(struct memoire *m)
{
    if (m->rend) *m->rend = m->d, *m->rend_taille = m->pos < m->len ? m->pos : m->len;
}
#include "ecrit_large.c"
static ssize_t es_ecrit(FILE *f, const void *s, size_t n)
{
    struct memoire *m = f->m;
    if (!m) return write(f->fd, s, n);
    if (m->large) return ecrit_large(m, s, n);
    if (m->ajout) m->pos = m->len;
    if (m->grandit) {
        if (m->pos + n + 1 > m->cap) {
            size_t cap = (m->pos + n + 1) * 2;
            char *d = realloc(m->d, cap);
            if (!d) { errno = ENOMEM; return -1; }
            memset(d + m->cap, 0, cap - m->cap);
            m->d = d; m->cap = cap;
        }
    } else {
        if (n > m->cap - m->pos) n = m->cap - m->pos;
        if (!n) { errno = ENOSPC; return -1; }
    }
    memcpy(m->d + m->pos, s, n); m->pos += n;
    if (m->pos > m->len) { m->len = m->pos; if (m->len < m->cap) m->d[m->len] = 0; }
    mem_rend(m);
    return (ssize_t)n;
}
static off_t es_deplace(FILE *f, off_t o, int w)
{
    struct memoire *m = f->m;
    if (!m) return lseek(f->fd, o, w);
    if (w != SEEK_SET && w != SEEK_CUR && w != SEEK_END) { errno = EINVAL; return -1; }
    off_t p = o + (off_t)(w == SEEK_CUR ? m->pos : w == SEEK_END ? m->len : 0);
    if (p < 0 || (!m->grandit && (size_t)p > m->cap)) { errno = EINVAL; return -1; }
    m->pos = p;
    mem_rend(m);
    return p;
}
static int es_ferme(FILE *f)
{
    struct memoire *m = f->m;
    if (!m) return close(f->fd);
    mem_rend(m);
    if (m->a_liberer) free(m->d);       /* le tampon d'open_memstream appartient a l'appelant */
    free(m); f->m = NULL;
    return 0;
}
static void prepare(FILE *f)
{
    if (!f->b) f->b = f->interne, f->taille = BUFSIZ;
    if (f->tampon < 0) { int e = errno; f->tampon = isatty(f->fd) ? _IOLBF : _IOFBF; errno = e; }
}
static int vide(FILE *f)
{
    size_t fait = 0;
    while (f->ecriture && fait < f->n) {
        ssize_t r = es_ecrit(f, f->b + fait, f->n - fait);
        if (r <= 0) { f->erreur = 1; f->n = 0; return EOF; }
        fait += r;
    }
    if (f->ecriture) f->n = 0;
    return 0;
}
/* rend au noyau ce qui a ete lu d'avance */
static void abandonne_lecture(FILE *f)
{
    if (!f->ecriture && f->n > f->pos) { int e = errno; es_deplace(f, -(long)(f->n - f->pos), SEEK_CUR); errno = e; }
    if (!f->ecriture) f->n = f->pos = 0;
    f->retour = EOF;
}
static void vide_tout(void) { fflush(NULL); }
static void inscrit(void) { static int fait; if (!fait) fait = 1, atexit(vide_tout); }
int fflush(FILE *f)
{
    prend_flux();
    int r = 0;
    if (f) r = vide(f);
    else for (int i = 0; i < FOPEN_MAX; i++) if (flux[i].ouvert) r |= vide(&flux[i]);
    lache_flux();
    return r;
}
