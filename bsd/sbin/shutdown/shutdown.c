/* shutdown -h|-p|-r|-k quand [message...] : annonce puis arrete, eteint ou redemarre.
   quand : now, +minutes, +secondess (un s final) ou hh:mm. -k annonce seulement. */
#include "../arreter.h"

static int usage(void)
{
    dprintf(2, "usage: shutdown -h|-p|-r|-k now|+minutes|+secondess|hh:mm [message...]\n");
    return 1;
}

/* secondes a attendre, -1 si l'ecriture est fausse */
static long delai(const char *s)
{
    char *f;
    if (!strcmp(s, "now")) return 0;
    if (*s == '+') {
        long n = strtol(s + 1, &f, 10);
        if (!isdigit((unsigned char)s[1]) || n > 100000) return -1;
        if (!*f) return n * 60;
        return !strcmp(f, "s") ? n : -1;
    }
    long h = strtol(s, &f, 10);
    if (!isdigit((unsigned char)*s) || *f != ':' || !isdigit((unsigned char)f[1])) return -1;
    long m = strtol(f + 1, &f, 10);
    if (*f || h > 23 || m > 59) return -1;
    time_t t = time(NULL);
    struct tm *d = localtime(&t);
    long ecart = h * 3600 + m * 60 - (d->tm_hour * 3600L + d->tm_min * 60 + d->tm_sec);
    return ecart < 0 ? ecart + 86400 : ecart;
}

static void annonce(const char *texte)
{
    int fd = open("/dev/console", O_WRONLY | O_NOCTTY);
    if (fd >= 0) { dprintf(fd, "\n*** %s ***\n", texte); close(fd); }
    openlog("shutdown", 0, LOG_USER);
    syslog(LOG_NOTICE, "%s", texte);
}

int main(int ac, char **av)
{
    int demande = 0, seulement = 0, choix = 0, c;
    while ((c = getopt(ac, av, "hprk")) != -1) {
        if (c == 'h') demande = RB_HALT_SYSTEM;
        else if (c == 'p') demande = RB_POWER_OFF;
        else if (c == 'r') demande = RB_AUTOBOOT;
        else if (c == 'k') seulement = 1;
        else return usage();
        choix += c != 'k';
    }
    if (choix > 1 || (!choix && !seulement) || optind >= ac) return usage();
    long s = delai(av[optind]);
    if (s < 0) return usage();
    if (geteuid()) { dprintf(2, "shutdown: reserve a root\n"); return 1; }
    char texte[256];
    int n = snprintf(texte, sizeof texte, "%s dans %ld s",
                     demande == RB_AUTOBOOT ? "redemarrage" : seulement ? "avis d'arret" : "arret", s);
    for (int i = optind + 1; i < ac && n < (int)sizeof texte - 1; i++)
        n += snprintf(texte + n, sizeof texte - n, "%s%s", i == optind + 1 ? " : " : " ", av[i]);
    annonce(texte);
    if (seulement) return 0;
    if (s) {                                  /* l'attente continue en arriere-plan */
        pid_t fils = fork();
        if (fils < 0) { perror("shutdown"); return 1; }
        if (fils) { printf("shutdown: en attente, processus %d (kill %d pour annuler)\n", fils, fils); return 0; }
        setsid();
        while ((s = sleep(s))) { }
        annonce("arret imminent");
    }
    return arreter("shutdown", demande, 1);
}
