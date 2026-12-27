/* bip [hertz [millisecondes]] : un son bref sur la carte son */
#include <libc.h>
#include <son.h>

#define BLOC 4096

int main(int ac, char **av)
{
    long hertz = ac > 1 ? atol(av[1]) : 880, ms = ac > 2 ? atol(av[2]) : 200;
    if (ac > 3 || hertz < 20 || hertz > 20000 || ms < 1 || ms > 10000) {
        dprintf(2, "usage: bip [hertz [millisecondes]]   (20 a 20000 Hz, 10 s au plus)\n");
        return 2;
    }
    int fd = open("/dev/son", O_WRONLY);
    if (fd < 0) { perror("bip: /dev/son"); return 1; }
    static int16_t bloc[2 * BLOC];
    uint32_t phase = 0;
    for (long reste = ms * SON_FREQUENCE / 1000; reste > 0; reste -= BLOC) {
        size_t n = reste < BLOC ? (size_t)reste : BLOC;
        son_ton(bloc, n, hertz, 12000, &phase);
        if (son_joue(fd, bloc, n)) { perror("bip"); return 1; }
    }
    return close(fd) ? 1 : 0;
}
