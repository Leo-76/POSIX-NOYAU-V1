/* les formes End, File et Data, communes aux quatre empreintes */
#include <libc.h>

static char *en_hexa(const unsigned char *e, size_t n, char *d)
{
    if (!d && !(d = malloc(2 * n + 1))) return NULL;
    for (size_t i = 0; i < n; i++) {
        d[2 * i] = "0123456789abcdef"[e[i] >> 4];
        d[2 * i + 1] = "0123456789abcdef"[e[i] & 15];
    }
    d[2 * n] = 0;
    return d;
}

#define FORMES(CTX, TAILLE, INIT, AJOUTE, FIN, END, FICHIER, DONNEES)          \
    char *END(CTX *c, char *d)                                                 \
    {                                                                          \
        unsigned char e[TAILLE];                                               \
        FIN(e, c);                                                             \
        return en_hexa(e, TAILLE, d);                                          \
    }                                                                          \
    char *FICHIER(const char *chemin, char *d)                                 \
    {                                                                          \
        CTX c;                                                                 \
        unsigned char t[1024];                                                 \
        ssize_t r;                                                             \
        int fd = open(chemin, O_RDONLY);                                       \
        if (fd < 0) return NULL;                                               \
        INIT(&c);                                                              \
        while ((r = read(fd, t, sizeof t)) > 0 || (r < 0 && errno == EINTR))   \
            if (r > 0) AJOUTE(&c, t, r);                                       \
        int code = errno;                                                      \
        close(fd);                                                             \
        if (r < 0) { errno = code; return NULL; }                              \
        return END(&c, d);                                                     \
    }                                                                          \
    char *DONNEES(const void *p, size_t n, char *d)                            \
    {                                                                          \
        CTX c;                                                                 \
        INIT(&c);                                                              \
        AJOUTE(&c, p, n);                                                      \
        return END(&c, d);                                                     \
    }
