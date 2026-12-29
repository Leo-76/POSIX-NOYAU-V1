/* libsbuf (-l sbuf) : chaines construites par morceaux, sans debordement */
#ifndef SBUF_H
#define SBUF_H
#include <libc.h>

struct sbuf {
    char *s_buf;
    size_t s_size, s_len;       /* place du tampon, caracteres ecrits */
    int s_flags, s_error;       /* s_error : 0, ENOMEM ou EINVAL, garde jusqu'a sbuf_clear */
};
#define SBUF_FIXEDLEN 0
#define SBUF_AUTOEXTEND 1

struct sbuf *sbuf_new(struct sbuf *, char *, int, int);
#define sbuf_new_auto() sbuf_new(NULL, NULL, 0, SBUF_AUTOEXTEND)
void sbuf_clear(struct sbuf *);
int sbuf_setpos(struct sbuf *, ssize_t);
int sbuf_bcat(struct sbuf *, const void *, size_t), sbuf_bcpy(struct sbuf *, const void *, size_t);
int sbuf_cat(struct sbuf *, const char *), sbuf_cpy(struct sbuf *, const char *);
int sbuf_putc(struct sbuf *, int);
int sbuf_printf(struct sbuf *, const char *, ...), sbuf_vprintf(struct sbuf *, const char *, va_list);
int sbuf_trim(struct sbuf *);
int sbuf_error(const struct sbuf *);
int sbuf_finish(struct sbuf *);
char *sbuf_data(struct sbuf *);
ssize_t sbuf_len(struct sbuf *);
int sbuf_done(const struct sbuf *);
void sbuf_delete(struct sbuf *);
#endif
