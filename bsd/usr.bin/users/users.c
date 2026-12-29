/* users : les noms des sessions ouvertes notees dans /var/run/utmpx, tries, sur une ligne */
#include "libc.h"
#include <utmpx.h>

#define NB 64

static int compare(const void *a, const void *b) { return strcmp(a, b); }

int main(int ac, char **av)
{
    if (ac > 1) { dprintf(2, "usage: users\n"); return 1; }
    static char noms[NB][33];
    int n = 0;
    struct utmpx *u;
    setutxent();
    while (n < NB && (u = getutxent())) {
        /* une session dont le processus a disparu n'est plus ouverte */
        if (u->ut_type != USER_PROCESS || (kill(u->ut_pid, 0) && errno == ESRCH)) continue;
        memcpy(noms[n], u->ut_user, 32);
        noms[n++][32] = 0;
    }
    endutxent();
    qsort(noms, n, sizeof noms[0], compare);
    for (int i = 0; i < n; i++) printf("%s%s", i ? " " : "", noms[i]);
    if (n) printf("\n");
    return 0;
}
