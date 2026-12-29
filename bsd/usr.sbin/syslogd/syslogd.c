/* syslogd [-F] [-f reglages] [-p prise] [-P fichier] : recoit les messages de syslog(3) sur
   /dev/log et les range d'apres /etc/syslog.conf. -F : reste au premier plan. SIGHUP relit les reglages.
   Ligne de reglage : categorie.niveau[;...] puis le fichier. « * » : tous ; « none » : aucun.
   Un niveau retient aussi les messages plus graves. */
#include "libc.h"
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <syslog.h>

#define REGLES 32
#define NCAT 24

struct regle { signed char seuil[NCAT]; char fichier[96]; };
static struct regle regles[REGLES];
static int nregles;
static volatile int relire = 1, fin;

static const char *const categories[NCAT] = { "kern", "user", "mail", "daemon", "auth", "syslog", "lpr", "news", "uucp", "cron",
    "authpriv", "ftp", "c12", "c13", "c14", "c15", "local0", "local1", "local2", "local3", "local4", "local5", "local6", "local7" };
static const char *const niveaux[8] = { "emerg", "alert", "crit", "err", "warning", "notice", "info", "debug" };

static void sighup(int s) { relire = 1; }
static void sigterm(int s) { fin = 1; }

static int rang(const char *mot, const char *const *liste, int n)
{
    for (int i = 0; i < n; i++) if (!strcmp(mot, liste[i])) return i;
    return -1;
}

static void lire(const char *chemin)
{
    nregles = 0;
    FILE *f = fopen(chemin, "r");
    if (f) {
        char l[256];
        while (nregles < REGLES && fgets(l, sizeof l, f)) {
            l[strcspn(l, "\n")] = 0;
            char *p = l + strspn(l, " \t");
            if (!*p || *p == '#') continue;
            char *q = p + strcspn(p, " \t");
            if (!*q) continue;
            *q++ = 0;
            q += strspn(q, " \t");
            if (*q != '/' || strlen(q) >= sizeof regles->fichier) continue;
            struct regle *r = &regles[nregles];
            memset(r->seuil, -1, sizeof r->seuil);
            char *sel;
            int bon = 1;
            while (bon && (sel = strsep(&p, ";"))) {
                char *niv = strchr(sel, '.');
                if (!niv) { bon = 0; break; }
                *niv++ = 0;
                int cat = rang(sel, categories, NCAT), s = !strcmp(niv, "*") ? 7 : rang(niv, niveaux, 8);
                if ((cat < 0 && strcmp(sel, "*")) || (s < 0 && strcmp(niv, "none"))) { bon = 0; break; }
                for (int i = 0; i < NCAT; i++) if (cat < 0 || i == cat) r->seuil[i] = (signed char)s;
            }
            if (bon) { strlcpy(r->fichier, q, sizeof r->fichier); nregles++; }
        }
        fclose(f);
    }
    if (!nregles) {                                  /* reglages absents : tout dans le journal */
        memset(regles[0].seuil, 7, NCAT);
        strlcpy(regles[0].fichier, "/var/log/messages", sizeof regles[0].fichier);
        nregles = 1;
    }
}

static void range(char *m, ssize_t n)
{
    int pri = LOG_USER | LOG_NOTICE;
    char *p = m;
    if (*p == '<') {
        long v = strtol(p + 1, &p, 10);
        if (*p == '>' && v >= 0 && v < NCAT * 8) pri = (int)v, p++;
        else p = m;
    }
    for (char *q = p; *q; q++) if ((unsigned char)*q < ' ' && *q != '\t') *q = q[1] ? ' ' : 0;
    char l[640];
    int k = snprintf(l, sizeof l, "%s\n", p);
    if (k >= (int)sizeof l) k = sizeof l - 1, l[k - 1] = '\n';
    for (int i = 0; i < nregles; i++) {
        if (regles[i].seuil[pri >> 3] < (pri & 7)) continue;
        int fd = open(regles[i].fichier, O_WRONLY | O_APPEND | O_CREAT | O_NOCTTY, 0640);
        if (fd < 0) continue;
        write(fd, l, k);
        close(fd);
    }
}

int main(int ac, char **av)
{
    const char *reglages = "/etc/syslog.conf", *prise = "/dev/log", *numero = "/var/run/syslogd.pid";
    int devant = 0, c;
    while ((c = getopt(ac, av, "Ff:p:P:")) != -1) {
        if (c == 'F') devant = 1;
        else if (c == 'f') reglages = optarg;
        else if (c == 'p') prise = optarg;
        else if (c == 'P') numero = optarg;
        else goto usage;
    }
    if (optind != ac) goto usage;
    if (geteuid()) { dprintf(2, "syslogd: reserve a root\n"); return 1; }
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    if (strlen(prise) >= sizeof a.sun_path) goto usage;
    strcpy(a.sun_path, prise);
    int s = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (s < 0) { perror("syslogd"); return 1; }
    if (!connect(s, (struct sockaddr *)&a, sizeof a)) { dprintf(2, "syslogd: deja lance sur %s\n", prise); return 1; }
    close(s);
    unlink(prise);                                   /* reste d'un arret brutal */
    s = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || chmod(prise, 0666)) { perror(prise); return 1; }
    fcntl(s, F_SETFD, FD_CLOEXEC);
    struct sigaction h = { .sa_handler = sighup }, t = { .sa_handler = sigterm };
    sigaction(SIGHUP, &h, NULL); sigaction(SIGTERM, &t, NULL); sigaction(SIGINT, &t, NULL);
    if (!devant && daemon(0, 0)) { perror("syslogd"); return 1; }
    FILE *f = fopen(numero, "w");
    if (f) { fprintf(f, "%d\n", getpid()); fclose(f); }
    while (!fin) {
        if (relire) relire = 0, lire(reglages);
        struct pollfd e = { s, POLLIN, 0 };
        if (poll(&e, 1, 1000) <= 0) continue;
        char m[600];
        ssize_t n = recv(s, m, sizeof m - 1, 0);
        if (n <= 0) continue;
        m[n] = 0;
        range(m, n);
    }
    /* ce qui est deja arrive est range avant de partir */
    fcntl(s, F_SETFL, O_NONBLOCK);
    char m[600];
    ssize_t n;
    while ((n = recv(s, m, sizeof m - 1, 0)) > 0) m[n] = 0, range(m, n);
    unlink(prise);
    unlink(numero);
    return 0;
usage:
    dprintf(2, "usage: syslogd [-F] [-f reglages] [-p prise] [-P fichier]\n");
    return 1;
}
