/* ifconfig [adresse [masque [passerelle]] | up | down] : la configuration IP du noyau.
   "up" prend les reglages du reseau "user" de QEMU. */
#include <libc.h>
#include <reseau_dev.h>
#include <reseau_ip.h>

static void montre(const char *nom, unsigned int a)
{
    const unsigned char *o = (const unsigned char *)&a;
    printf(" %s %d.%d.%d.%d", nom, o[0], o[1], o[2], o[3]);
}
static int lit(const char *t, unsigned int *a)
{
    return ip_lit(t, (uint8_t *)a);
}
int main(int ac, char **av)
{
    int fd = open("/dev/reseau", O_RDONLY);
    if (fd < 0) { perror("ifconfig: /dev/reseau"); return 1; }
    struct reseau_ip c;
    if (ac == 1) {
        if (syscall(SYS_ioctl, fd, RESEAU_LIT_IP, (long)&c)) { perror("ifconfig"); return 1; }
        if (!c.adresse) { puts("eth0 eteinte"); return 0; }
        printf("eth0");
        montre("adresse", c.adresse);
        montre("masque", c.masque);
        montre("passerelle", c.passerelle);
        putchar('\n');
        return 0;
    }
    memset(&c, 0, sizeof c);
    if (ac == 2 && !strcmp(av[1], "up")) lit("10.0.2.15", &c.adresse), lit("255.255.255.0", &c.masque), lit("10.0.2.2", &c.passerelle);
    else if (!(ac == 2 && !strcmp(av[1], "down"))) {
        lit("255.255.255.0", &c.masque);
        if (ac > 4 || lit(av[1], &c.adresse) || (ac > 2 && lit(av[2], &c.masque)) || (ac > 3 && lit(av[3], &c.passerelle))) {
            dprintf(2, "usage: ifconfig [adresse [masque [passerelle]] | up | down]\n");
            return 2;
        }
    }
    if (syscall(SYS_ioctl, fd, RESEAU_POSE_IP, (long)&c)) { perror("ifconfig"); return 1; }
    return 0;
}
