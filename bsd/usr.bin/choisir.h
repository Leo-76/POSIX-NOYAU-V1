/* choix des processus, commun a pgrep, pkill et killall : la table du noyau
   (SYS_procliste) ne donne que le nom du programme, pas ses arguments */
#include "libc.h"

#define NB_MAX 128

static struct procinfo liste[NB_MAX];

/* les vivants, sans la commande elle-meme ; rend leur nombre, -1 si l'appel echoue */
static int lire_processus(void)
{
    long n = syscall(SYS_procliste, (long)liste, NB_MAX, 0);
    int gardes = 0;
    for (long i = 0; i < n; i++)
        if (!liste[i].zombie && liste[i].pid != getpid()) liste[gardes++] = liste[i];
    return n < 0 ? -1 : gardes;
}
/* un nom d'utilisateur ou un numero ; -1 s'il est inconnu */
static long numero_utilisateur(const char *s)
{
    struct passwd *p = getpwnam(s);
    char *f;
    if (p) return p->pw_uid;
    long v = strtol(s, &f, 10);
    return isdigit((unsigned char)*s) && !*f ? v : -1;
}
/* -9, -KILL ou -SIGKILL ; 0 si le mot n'est pas un signal */
static int signal_de(const char *mot)
{
    int s;
    if (mot[0] != '-' || !mot[1]) return 0;
    mot++;
    if (!strncmp(mot, "SIG", 3)) mot += 3;
    return str2sig(mot, &s) ? 0 : s;
}
