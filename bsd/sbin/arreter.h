/* la fin commune de reboot et shutdown : prevenir les processus, ecrire les caches, appeler le noyau */
#include "libc.h"
#include <sys/reboot.h>
#include <syslog.h>

static int arreter(const char *qui, int demande, int doucement)
{
    openlog(qui, 0, LOG_USER);
    syslog(LOG_NOTICE, "%s demande", demande == RB_AUTOBOOT ? "redemarrage" : "arret");
    /* la mort du shell envoie SIGHUP a ce programme : il doit aller jusqu'au bout */
    signal(SIGHUP, SIG_IGN); signal(SIGTERM, SIG_IGN); signal(SIGINT, SIG_IGN); signal(SIGTSTP, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);
    if (doucement) {
        sync();
        kill(-1, SIGTERM); kill(-1, SIGCONT);
        sleep(2);
        kill(-1, SIGKILL);
    }
    sync();
    reboot(demande);
    perror(qui);
    return 1;
}
