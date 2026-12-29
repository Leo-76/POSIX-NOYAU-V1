/* reboot [-hpq] : redemarre la machine ; -h l'arrete, -p l'eteint, -q sans prevenir les processus */
#include "../arreter.h"

int main(int ac, char **av)
{
    int demande = RB_AUTOBOOT, doucement = 1, c;
    while ((c = getopt(ac, av, "hpq")) != -1) {
        if (c == 'h') demande = RB_HALT_SYSTEM;
        else if (c == 'p') demande = RB_POWER_OFF;
        else if (c == 'q') doucement = 0;
        else goto usage;
    }
    if (optind != ac) goto usage;
    if (geteuid()) { dprintf(2, "reboot: reserve a root\n"); return 1; }
    return arreter("reboot", demande, doucement);
usage:
    dprintf(2, "usage: reboot [-hpq]\n");
    return 1;
}
