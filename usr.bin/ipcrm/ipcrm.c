/* ipcrm : supprime des files de messages, des segments partages, des ensembles de semaphores */
#include "libc.h"
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>

static int usage(void)
{
    fputs("usage: ipcrm [-q msgid|-Q msgkey|-s semid|-S semkey|-m shmid|-M shmkey]...\n", stderr);
    return 2;
}
int main(int argc, char **argv)
{
    int r = 0;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "--")) return i + 1 < argc ? usage() : r;
        if (a[0] != '-' || !a[1] || !strchr("qQsSmM", a[1])) return usage();
        char o = a[1];
        const char *v = a[2] ? a + 2 : ++i < argc ? argv[i] : NULL;
        if (!v) return usage();
        char *fin;
        long n = strtol(v, &fin, 0);
        if (*fin || fin == v) { fprintf(stderr, "ipcrm: %s: nombre attendu\n", v); r = 1; continue; }
        int id = (int)n;
        if (o == 'Q') id = n ? msgget((key_t)n, 0) : -1;
        if (o == 'S') id = n ? semget((key_t)n, 0, 0) : -1;
        if (o == 'M') id = n ? shmget((key_t)n, 0, 0) : -1;
        int e = -1;
        if (id >= 0) e = o == 'q' || o == 'Q' ? msgctl(id, IPC_RMID, NULL) : o == 's' || o == 'S' ? semctl(id, 0, IPC_RMID) : shmctl(id, IPC_RMID, NULL);
        else if (strchr("QSM", o) && !n) errno = ENOENT;
        if (e) { fprintf(stderr, "ipcrm: -%c %s: %s\n", o, v, strerror(errno)); r = 1; }
    }
    return r;
}
