/* lastcomm [-f fichier] [commande...] : les processus termines, du plus recent au plus ancien,
   d'apres le journal de la comptabilite (accton /var/log/pacct). S : tue par un signal. */
#include <libc.h>
#include <compta.h>
#include <pwd.h>
#include <time.h>

int main(int ac, char **av)
{
    const char *fichier = "/var/log/pacct";
    int i = 1;
    if (i + 1 < ac && !strcmp(av[i], "-f")) fichier = av[i + 1], i += 2;
    int fd = open(fichier, O_RDONLY);
    if (fd < 0) { perror(fichier); return 1; }
    off_t n = lseek(fd, 0, SEEK_END) / (off_t)sizeof(struct compta);
    while (n-- > 0) {
        struct compta e;
        if (lseek(fd, n * (off_t)sizeof e, SEEK_SET) < 0 || read(fd, &e, sizeof e) != sizeof e) { perror(fichier); return 1; }
        e.nom[sizeof e.nom - 1] = 0;
        int voulu = i == ac;
        for (int k = i; k < ac; k++) voulu |= !strcmp(av[k], e.nom);
        if (!voulu) continue;
        struct passwd *p = getpwuid(e.uid);
        char date[32];
        time_t t = e.debut;
        strftime(date, sizeof date, "%d/%m %H:%M:%S", localtime(&t));
        printf("%-15s %c %-10s %7.2f s  %s\n", e.nom, e.drapeaux & COMPTA_SIGNAL ? 'S' : '-', p ? p->pw_name : "?",
               (double)(e.utime + e.stime) / sysconf(_SC_CLK_TCK), date);
    }
    close(fd);
    return fflush(stdout) ? 1 : 0;
}
