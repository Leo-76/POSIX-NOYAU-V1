/* commun a adduser et vipw : /etc/ptmp sert de verrou et de copie de travail ; le fichier est
   remplace par renommage, jamais reecrit sur place */
#include "libc.h"

#define VERROU "/etc/ptmp"

static int verrouille(const char *qui)
{
    int fd = open(VERROU, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) dprintf(2, "%s: %s : %s (une autre modification est-elle en cours ?)\n", qui, VERROU, strerror(errno));
    return fd;
}

/* recopie tout un fichier ; -1 en cas d'erreur */
static int recopie(const char *de, int vers)
{
    int fd = open(de, O_RDONLY);
    if (fd < 0) return -1;
    char t[512];
    ssize_t n;
    while ((n = read(fd, t, sizeof t)) > 0) if (write(vers, t, n) != n) break;
    close(fd);
    return n ? -1 : 0;
}
