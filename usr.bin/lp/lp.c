/* lp [-cmsw] [-d destination] [-n copies] [-o option] [-t titre] [fichier...]
   La seule destination est lp0, le port parallele (/dev/lp0). Il n'y a pas de file d'attente :
   l'impression est faite avant que lp ne rende la main. */
#include <libc.h>
#include <posix.h>
#include <stdlib.h>

static int crlf;
static int envoie(int s, const char *b, size_t n)
{
    while (n) { ssize_t k = write(s, b, n); if (k <= 0) return -1; b += k; n -= k; }
    return 0;
}
static int imprime(int s, int e)
{
    char b[512], c[1024];
    ssize_t n;
    while ((n = read(e, b, sizeof b)) > 0) {
        size_t k = 0;
        for (ssize_t i = 0; i < n; i++) { if (crlf && b[i] == '\n') c[k++] = '\r'; c[k++] = b[i]; }
        if (envoie(s, c, k)) return -1;
    }
    return n < 0 ? -2 : 0;
}
int main(int ac, char **av)
{
    static const char *u = "usage: lp [-cmsw] [-d destination] [-n copies] [-o crlf] [-t titre] [fichier...]";
    const char *dest = NULL;
    int o, muet = 0, courrier = 0, ecran = 0;
    long copies = 1;
    while ((o = getopt(ac, av, "cd:mn:o:st:w")) != -1) {
        if (o == 'c' || o == 't') continue;     /* rien n'est differe, et il n'y a pas de page de garde */
        else if (o == 'd') dest = optarg;
        else if (o == 'm') courrier = 1;
        else if (o == 'w') ecran = 1;
        else if (o == 's') muet = 1;
        else if (o == 'n') { char *f; copies = strtol(optarg, &f, 10); if (*f || copies < 1 || copies > 999) { dprintf(2, "lp: nombre de copies incorrect\n"); return 1; } }
        else if (o == 'o') { if (strcmp(optarg, "crlf")) { dprintf(2, "lp: option d'imprimante inconnue : %s\n", optarg); return 1; } crlf = 1; }
        else { dprintf(2, "%s\n", u); return 1; }
    }
    if (!dest || !*dest) dest = getenv("LPDEST");
    if (!dest || !*dest) dest = getenv("PRINTER");
    if (dest && *dest && strcmp(dest, "lp0")) { dprintf(2, "lp: destination inconnue : %s (seule lp0 existe)\n", dest); return 1; }
    int s = open("/dev/lp0", O_WRONLY);
    if (s < 0) { dprintf(2, "lp: pas d'imprimante : /dev/lp0 : %s\n", strerror(errno)); return 1; }
    int statut = 0, faits = 0;
    int n = ac - optind;
    /* l'entree standard est copiee pour pouvoir la relire a chaque copie */
    for (int k = 0; k < (n ? n : 1); k++) {
        const char *nom = n ? av[optind + k] : "-";
        int e = strcmp(nom, "-") ? open(nom, O_RDONLY) : 0;
        if (e < 0) { perror(nom); statut = 1; continue; }
        if (!e && copies > 1) {
            char t[] = "/tmp/lpXXXXXX", b[512];
            ssize_t r;
            e = mkstemp(t);
            if (e < 0) { perror(t); return 1; }
            unlink(t);
            while ((r = read(0, b, sizeof b)) > 0) if (envoie(e, b, r)) { perror(t); return 1; }
        }
        for (long c = 0; c < copies; c++) {
            if (c || e) lseek(e, 0, SEEK_SET);
            int r = imprime(s, e);
            if (r) { dprintf(2, "lp: %s : %s\n", r == -2 ? nom : "/dev/lp0", strerror(errno)); return 1; }
        }
        if (e) close(e);
        faits++;
    }
    close(s);
    if (faits && !muet) printf("request id is lp0-%d (%d file(s))\n", (int)getpid(), faits);
    fflush(stdout);
    if (faits && ecran) dprintf(2, "lp: lp0-%d imprime\n", (int)getpid());
    if (faits && courrier) {
        const char *qui = getenv("LOGNAME");
        char cmd[160];
        snprintf(cmd, sizeof cmd, "echo lp0-%d imprime | mailx -s lp %s", (int)getpid(), qui && *qui && !strpbrk(qui, " ;|&<>$`'\"\\()") ? qui : "root");
        if (system(cmd)) dprintf(2, "lp: avis non envoye\n");
    }
    return statut;
}
