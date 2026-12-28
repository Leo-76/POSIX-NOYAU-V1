/* souris [-n nombre] : affiche les mouvements de la souris USB et la position cumulee */
#include <libc.h>

int main(int ac, char **av)
{
    long reste = -1;
    if (ac == 3 && !strcmp(av[1], "-n")) reste = atol(av[2]);
    if ((ac != 1 && ac != 3) || (ac == 3 && reste < 1)) {
        dprintf(2, "usage: souris [-n nombre]\n");
        return 2;
    }
    int fd = open("/dev/souris", O_RDONLY);
    if (fd < 0) { perror("souris: /dev/souris"); return 1; }
    long x = 0, y = 0;
    char bloc[256];
    while (reste) {
        ssize_t n = read(fd, bloc, sizeof bloc - 1);
        if (n <= 0) { perror("souris"); return 1; }
        bloc[n] = 0;
        for (char *p = bloc; *p && reste; reste--) {
            long dx = strtol(p, &p, 10), dy = strtol(p, &p, 10), boutons = strtol(p, &p, 10);
            if (*p == '\n') p++;
            x += dx; y += dy;
            printf("x=%ld y=%ld boutons=%ld%ld%ld\n", x, y, boutons & 1, boutons >> 1 & 1, boutons >> 2 & 1);
        }
        fflush(stdout);
    }
    return 0;
}
