/* redemarrer, arreter ou eteindre la machine (root) */
#ifndef SYS_REBOOT_H
#define SYS_REBOOT_H
#include "../libc.h"
#define RB_AUTOBOOT REBOOT_RELANCE
#define RB_HALT_SYSTEM REBOOT_ARRET
#define RB_POWER_OFF REBOOT_ETEINT
int reboot(int);
#endif
