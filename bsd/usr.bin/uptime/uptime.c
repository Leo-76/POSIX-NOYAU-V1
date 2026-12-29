/* uptime : heure courante et duree depuis le demarrage */
#include "libc.h"

int main(int ac, char **av)
{
    struct timespec t;
    if (ac > 1) { dprintf(2, "usage: uptime\n"); return 1; }
    if (clock_gettime(CLOCK_MONOTONIC, &t)) { perror("uptime"); return 1; }
    time_t maintenant = time(NULL);
    char h[16];
    strftime(h, sizeof h, "%H:%M:%S", localtime(&maintenant));
    long m = t.tv_sec / 60, j = m / 1440;
    printf(" %s en marche depuis ", h);
    if (j) printf("%ld jour%s, ", j, j > 1 ? "s" : "");
    printf("%ld:%02ld", m / 60 % 24, m % 60);
    double c[3];
    if (getloadavg(c, 3) == 3) printf(", charge : %.2f, %.2f, %.2f", c[0], c[1], c[2]);
    printf("\n");
    return 0;
}
