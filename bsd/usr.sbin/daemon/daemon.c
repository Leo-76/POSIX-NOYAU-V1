/* daemon [-cfr] [-p fichier] [-P fichier] [-o fichier] commande [argument...] : lance la commande
   detachee du terminal. -c : depuis / ; -f : entrees et sorties sur /dev/null ; -o : sorties
   ajoutees au fichier ; -p : numero de la commande ; -P : numero du surveillant ; -r : la relance. */
#include "libc.h"

static volatile int fin, fils;

static void arret(int s)
{
    fin = 1;
    if (fils > 0) kill(fils, SIGTERM);
}

static int usage(void)
{
    dprintf(2, "usage: daemon [-cfr] [-p fichier] [-P fichier] [-o fichier] commande [argument...]\n");
    return 1;
}

/* refuse si le numero note dans le fichier designe un processus vivant */
static int occupe(const char *chemin)
{
    FILE *f = chemin ? fopen(chemin, "r") : NULL;
    if (!f) return 0;
    char l[32];
    int pid = fgets(l, sizeof l, f) ? atoi(l) : 0;
    fclose(f);
    if (pid <= 1 || (kill(pid, 0) && errno == ESRCH)) return 0;
    dprintf(2, "daemon: deja lance, processus %d (%s)\n", pid, chemin);
    return 1;
}

static int note(const char *chemin, int pid)
{
    if (!chemin) return 0;
    FILE *f = fopen(chemin, "w");
    if (!f) return -1;
    fprintf(f, "%d\n", pid);
    return fclose(f) ? -1 : 0;
}

int main(int ac, char **av)
{
    int racine = 0, muet = 0, relance = 0, c;
    const char *pid = NULL, *surveillant = NULL, *sortie = NULL;
    while ((c = getopt(ac, av, "+cfrp:P:o:")) != -1) {
        if (c == 'c') racine = 1;
        else if (c == 'f') muet = 1;
        else if (c == 'r') relance = 1;
        else if (c == 'p') pid = optarg;
        else if (c == 'P') surveillant = optarg;
        else if (c == 'o') sortie = optarg;
        else return usage();
    }
    if (optind >= ac) return usage();
    if (occupe(pid) || occupe(surveillant)) return 3;
    int s = -1;
    if (sortie && (s = open(sortie, O_WRONLY | O_CREAT | O_APPEND, 0644)) < 0) { perror(sortie); return 1; }

    pid_t p = fork();
    if (p < 0) { perror("daemon"); return 1; }
    if (p) {
        /* attendre que les fichiers de numeros soient ecrits */
        int e = 1;
        while (waitpid(p, &e, 0) < 0 && errno == EINTR) { }
        return WIFEXITED(e) ? WEXITSTATUS(e) : 1;
    }
    setsid();
    int tube[2];
    if (pipe(tube)) _exit(1);
    p = fork();
    if (p < 0) _exit(1);
    if (p) {                                        /* rend la main quand le demon est pret */
        close(tube[1]);
        char ok = 0;
        _exit(read(tube[0], &ok, 1) == 1 ? 0 : 1);
    }
    close(tube[0]);
    if (note(surveillant, getpid())) { perror(surveillant); _exit(1); }
    if (racine && chdir("/")) _exit(1);
    int nul = open("/dev/null", O_RDWR);
    if (nul < 0) _exit(1);
    dup2(nul, 0);
    int surveille = relance || pid || surveillant;
    if (!surveille) {
        if (s >= 0) dup2(s, 1), dup2(s, 2);
        else if (muet) dup2(nul, 1), dup2(nul, 2);
        close(nul);
        fcntl(tube[1], F_SETFD, FD_CLOEXEC);
        write(tube[1], "o", 1);
        execvp(av[optind], av + optind);
        perror(av[optind]);
        _exit(127);
    }
    signal(SIGTERM, arret);
    int premier = 1;
    do {
        fils = fork();
        if (!fils) {
            signal(SIGTERM, SIG_DFL);
            close(tube[1]);
            if (s >= 0) dup2(s, 1), dup2(s, 2);
            else if (muet) dup2(nul, 1), dup2(nul, 2);
            close(nul);
            execvp(av[optind], av + optind);
            perror(av[optind]);
            _exit(127);
        }
        if (fils < 0 || note(pid, fils)) break;
        if (premier) {
            premier = 0;
            write(tube[1], "o", 1);
            close(tube[1]);
            if (muet || s >= 0) dup2(nul, 1), dup2(nul, 2);
        }
        int e;
        while (waitpid(fils, &e, 0) < 0 && errno == EINTR) { }
        fils = 0;
        if (relance && !fin) sleep(1);
    } while (relance && !fin);
    if (pid) unlink(pid);
    if (surveillant) unlink(surveillant);
    _exit(0);
}
