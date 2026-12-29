/* atrun : execute une fois les travaux de at dont l'heure est venue, sans le demon cron */
#include <libc.h>

#define TRAVAUX "/var/spool/at"
#include "travaux.h"

int main(int ac, char **av)
{
    (void)av;
    if (ac != 1) { dprintf(2, "usage: atrun\n"); return 2; }
    if (getuid()) { dprintf(2, "atrun: reserve a root\n"); return 1; }
    if (chdir("/")) return 1;
    passe_travaux(time(0));
    return 0;
}
