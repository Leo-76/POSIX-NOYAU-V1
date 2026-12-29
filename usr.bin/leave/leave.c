/* leave HHMM | +HHMM : rappelle qu'il faut partir, a l'heure dite ou apres la duree. Le rappel attend
   en arriere-plan et s'ecrit sur le terminal. */
#include <libc.h>
#include <time.h>

int main(int ac, char **av)
{
    const char *s = ac == 2 ? av[1] : "";
    int dans = *s == '+';
    if (dans) s++;
    char *f;
    long v = strtol(s, &f, 10);
    if (!isdigit((unsigned char)*s) || *f || strlen(s) > 4 || v % 100 > 59 || (!dans && v / 100 > 23)) {
        dprintf(2, "usage: leave HHMM | +HHMM\n");
        return 2;
    }
    long secondes = v / 100 * 3600 + v % 100 * 60;
    if (!dans) {
        time_t t = time(NULL);
        struct tm *h = localtime(&t);
        secondes -= h->tm_hour * 3600L + h->tm_min * 60 + h->tm_sec;
        if (secondes < 0) secondes += 86400;
    }
    time_t heure = time(NULL) + secondes;
    char texte[16];
    strftime(texte, sizeof texte, "%H:%M", localtime(&heure));
    printf("rappel a %s\n", texte);
    fflush(stdout);
    pid_t p = fork();
    if (p < 0) { perror("leave"); return 1; }
    if (p) return 0;
    sleep(secondes);
    printf("\a\nIl est %s : il faut partir.\n", texte);
    return 0;
}
