/* Le tampon garde toujours un octet pour le zero final. Une fois sbuf_finish appele,
   les ecritures sont refusees jusqu'a sbuf_clear. */
#include <sbuf.h>

#define FINI 0x100              /* sbuf_finish est passe */
#define TAMPON_A_NOUS 0x200
#define STRUCT_A_NOUS 0x400
#define DEPART 64

struct sbuf *sbuf_new(struct sbuf *s, char *tampon, int place, int drapeaux)
{
    if (place < 0 || (drapeaux & ~SBUF_AUTOEXTEND) || (tampon && !place)) { errno = EINVAL; return NULL; }
    int a_nous = 0;
    if (!s) {
        if (!(s = malloc(sizeof *s))) return NULL;
        a_nous = STRUCT_A_NOUS;
    }
    s->s_size = place ? (size_t)place : DEPART;
    s->s_flags = drapeaux | a_nous;
    if (!tampon) {
        if (!(tampon = malloc(s->s_size))) {
            if (a_nous) free(s);
            return NULL;
        }
        s->s_flags |= TAMPON_A_NOUS;
    }
    s->s_buf = tampon;
    sbuf_clear(s);
    return s;
}

void sbuf_clear(struct sbuf *s)
{
    s->s_flags &= ~FINI;
    s->s_len = 0;
    s->s_error = 0;
    s->s_buf[0] = 0;
}

static int refus(struct sbuf *s)
{
    return s->s_error || (s->s_flags & FINI);
}

/* place pour n caracteres de plus et le zero ; 0, ou -1 et s_error */
static int agrandit(struct sbuf *s, size_t n)
{
    if (n < s->s_size - s->s_len) return 0;
    if (!(s->s_flags & SBUF_AUTOEXTEND) || n > SIZE_MAX / 4 - s->s_len) goto plein;
    size_t place = s->s_size;
    while (place <= s->s_len + n) place *= 2;
    char *t = malloc(place);
    if (!t) goto plein;
    memcpy(t, s->s_buf, s->s_len + 1);
    if (s->s_flags & TAMPON_A_NOUS) free(s->s_buf);       /* jamais le tampon de l'appelant */
    s->s_buf = t;
    s->s_size = place;
    s->s_flags |= TAMPON_A_NOUS;
    return 0;
plein:
    s->s_error = ENOMEM;
    return -1;
}

int sbuf_bcat(struct sbuf *s, const void *d, size_t n)
{
    if (refus(s)) return -1;
    if (agrandit(s, n)) {                  /* tampon fixe : ce qui tient est garde */
        n = s->s_size - s->s_len - 1;
        memcpy(s->s_buf + s->s_len, d, n);
        s->s_len += n;
        s->s_buf[s->s_len] = 0;
        return -1;
    }
    memcpy(s->s_buf + s->s_len, d, n);
    s->s_len += n;
    s->s_buf[s->s_len] = 0;
    return 0;
}

int sbuf_bcpy(struct sbuf *s, const void *d, size_t n)
{
    sbuf_clear(s);
    return sbuf_bcat(s, d, n);
}

int sbuf_cat(struct sbuf *s, const char *t) { return sbuf_bcat(s, t, strlen(t)); }
int sbuf_cpy(struct sbuf *s, const char *t) { return sbuf_bcpy(s, t, strlen(t)); }

int sbuf_putc(struct sbuf *s, int c)
{
    char o = (char)c;
    return sbuf_bcat(s, &o, 1);
}

int sbuf_vprintf(struct sbuf *s, const char *format, va_list a)
{
    if (refus(s)) return -1;
    va_list encore;
    va_copy(encore, a);
    int n = vsnprintf(s->s_buf + s->s_len, s->s_size - s->s_len, format, a), r = 0;
    if (n < 0) s->s_error = EINVAL, r = -1;
    else if ((size_t)n < s->s_size - s->s_len) s->s_len += n;
    else if (!agrandit(s, n)) {
        vsnprintf(s->s_buf + s->s_len, s->s_size - s->s_len, format, encore);
        s->s_len += n;
    } else {
        s->s_len = s->s_size - 1;          /* vsnprintf a rempli et termine le tampon */
        r = -1;
    }
    va_end(encore);
    return r;
}

int sbuf_printf(struct sbuf *s, const char *format, ...)
{
    va_list a;
    va_start(a, format);
    int r = sbuf_vprintf(s, format, a);
    va_end(a);
    return r;
}

int sbuf_setpos(struct sbuf *s, ssize_t position)
{
    if ((s->s_flags & FINI) || position < 0 || (size_t)position > s->s_len) return -1;
    s->s_len = position;
    s->s_buf[position] = 0;
    return 0;
}

int sbuf_trim(struct sbuf *s)
{
    if (refus(s)) return -1;
    while (s->s_len && isspace((u8)s->s_buf[s->s_len - 1])) s->s_len--;
    s->s_buf[s->s_len] = 0;
    return 0;
}

int sbuf_error(const struct sbuf *s) { return s->s_error; }

int sbuf_finish(struct sbuf *s)
{
    s->s_buf[s->s_len] = 0;
    s->s_flags |= FINI;
    if (!s->s_error) return 0;
    errno = s->s_error;
    return -1;
}

char *sbuf_data(struct sbuf *s) { return s->s_buf; }
ssize_t sbuf_len(struct sbuf *s) { return s->s_error ? -1 : (ssize_t)s->s_len; }
int sbuf_done(const struct sbuf *s) { return (s->s_flags & FINI) != 0; }

void sbuf_delete(struct sbuf *s)
{
    int drapeaux = s->s_flags;
    if (drapeaux & TAMPON_A_NOUS) free(s->s_buf);
    memset(s, 0, sizeof *s);
    if (drapeaux & STRUCT_A_NOUS) free(s);
}
