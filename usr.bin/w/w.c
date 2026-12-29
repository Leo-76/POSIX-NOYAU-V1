/* w : depuis quand la machine tourne, la charge, puis les sessions ouvertes (/var/run/utmpx) avec la
   commande de chacune. Sans session de login (console en shell root), la liste est vide. */
#include <libc.h>
#include <time.h>
#include <utmpx.h>
#include <sys/user.h>

int main(int ac, char **av)
{
    if (ac > 1) { dprintf(2, "usage: w\n"); return 2; }
    time_t maintenant = time(NULL), demarrage = 0;
    struct utmpx *u;
    int n = 0;
    setutxent();
    while ((u = getutxent()))
        if (u->ut_type == BOOT_TIME) demarrage = u->ut_tv.tv_sec;
        else if (u->ut_type == USER_PROCESS) n++;
    double charge[3] = { 0, 0, 0 };
    getloadavg(charge, 3);
    long age = demarrage ? maintenant - demarrage : 0;
    char heure[16];
    strftime(heure, sizeof heure, "%H:%M", localtime(&maintenant));
    printf("%s  en marche depuis %ld:%02ld, %d session%s, charge %.2f %.2f %.2f\n", heure, age / 3600, age / 60 % 60, n,
           n > 1 ? "s" : "", charge[0], charge[1], charge[2]);
    puts("UTILISATEUR      TERMINAL     DEPUIS  COMMANDE");
    setutxent();
    while ((u = getutxent())) {
        if (u->ut_type != USER_PROCESS) continue;
        struct kinfo_proc k;
        time_t t = u->ut_tv.tv_sec;
        strftime(heure, sizeof heure, "%H:%M", localtime(&t));
        printf("%-16.31s %-12.31s %-7s %s\n", u->ut_user, u->ut_line, heure,
               kinfo_getproc(u->ut_pid, &k) ? "-" : k.ki_comm);
    }
    endutxent();
    return 0;
}
