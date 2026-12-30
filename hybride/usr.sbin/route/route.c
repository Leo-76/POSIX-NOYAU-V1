/* route [show] | route add dest/bits passerelle | route del dest/bits : les routes ajoutees au
   reseau de la carte et a la passerelle par defaut. */
#include <libc.h>
#include <reseau_dev.h>
#include <reseau_ip.h>

static int usage(void)
{
    dprintf(2, "usage: route [show] | add dest/bits passerelle | del dest/bits\n");
    return 2;
}
static int lit(const char *t, unsigned int *a) { return ip_lit(t, (uint8_t *)a); }
/* "192.168.5.0/24" : adresse et masque, en ordre reseau */
static int lit_prefixe(char *t, struct reseau_route *r)
{
    char *barre = strchr(t, '/'), *fin;
    if (!barre || !barre[1]) return -1;
    *barre = 0;
    long bits = strtol(barre + 1, &fin, 10);
    if (*fin || bits < 0 || bits > 32 || lit(t, &r->dest)) return -1;
    unsigned char *m = (unsigned char *)&r->masque;
    for (int i = 0; i < 4; i++) {
        long k = bits - 8 * i;
        m[i] = k >= 8 ? 255 : k <= 0 ? 0 : (unsigned char)(255 << (8 - k));
    }
    return 0;
}
static void adresse(unsigned int a)
{
    const unsigned char *o = (const unsigned char *)&a;
    char t[16];
    snprintf(t, sizeof t, "%d.%d.%d.%d", o[0], o[1], o[2], o[3]);
    printf("%-17s", t);
}
int main(int ac, char **av)
{
    int fd = open("/dev/reseau", O_RDONLY);
    if (fd < 0) { perror("route: /dev/reseau"); return 1; }
    struct reseau_route r = { 0 };
    if (ac == 1 || (ac == 2 && !strcmp(av[1], "show"))) {
        printf("destination      masque           passerelle\n");
        for (; !syscall(SYS_ioctl, fd, RESEAU_LIT_ROUTE, (long)&r); r.rang++) {
            adresse(r.dest); adresse(r.masque); adresse(r.via); printf("\n");
        }
        return 0;
    }
    int ajoute = ac == 4 && !strcmp(av[1], "add"), retire = ac == 3 && !strcmp(av[1], "del");
    if ((!ajoute && !retire) || lit_prefixe(av[2], &r) || (ajoute && lit(av[3], &r.via))) return usage();
    if (syscall(SYS_ioctl, fd, ajoute ? RESEAU_AJOUTE_ROUTE : RESEAU_RETIRE_ROUTE, (long)&r)) {
        perror("route");
        return 1;
    }
    return 0;
}
