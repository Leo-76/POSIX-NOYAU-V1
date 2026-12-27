/* envoi a la carte, qui prend les donnees par blocs */
#include <libc.h>
#include <son.h>

int son_joue(int fd, const int16_t *s, size_t trames)
{
    const char *p = (const char *)s;
    size_t n = trames * 4;
    while (n) {
        ssize_t k = write(fd, p, n);
        if (k <= 0) return -1;
        p += k;
        n -= (size_t)k;
    }
    return 0;
}
