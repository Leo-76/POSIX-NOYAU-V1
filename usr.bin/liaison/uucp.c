/* uucp fichier machine:nom ; uucp machine:nom fichier ; uucpd [-p port] [dossier]
   Copie de fichiers entre deux machines par TCP. uucpd ne sert que les fichiers ordinaires d'un seul dossier
   (/var/spool/uucppublic). Aucune authentification : reseau de confiance seulement. */
#include "liaison.h"
#include <reseau_ip.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 540
#define MAXI (1 << 20)

static int lit_ligne(int s, char *l, size_t n)
{
    size_t k = 0;
    char c;
    while (k < n - 1 && read(s, &c, 1) == 1) {
        if (c == '\n') { l[k] = 0; return 0; }
        l[k++] = c;
    }
    return -1;
}
/* copie exactement n octets */
static int transvase(int de, int vers, long n)
{
    char t[1024];
    while (n > 0) {
        ssize_t k = read(de, t, n < (long)sizeof t ? (size_t)n : sizeof t);
        if (k <= 0 || tout_ecrire(vers, t, k)) return -1;
        n -= k;
    }
    return 0;
}
/* un nom simple : pas de chemin, rien qui commence par un point */
static int nom_sur(const char *s) { return *s && *s != '.' && !strchr(s, '/') && strlen(s) < 64; }

static void sert(int s)
{
    char l[256], nom[128];
    long taille;
    struct stat st;
    if (lit_ligne(s, l, sizeof l)) return;
    if (sscanf(l, "PUT %127s %ld", nom, &taille) == 2) {
        if (!nom_sur(nom) || taille < 0 || taille > MAXI) { dprintf(s, "ERR nom ou taille refuses\n"); return; }
        int f = open(nom, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
        if (f < 0) { dprintf(s, "ERR %s\n", strerror(errno)); return; }
        dprintf(s, "OK\n");
        int rate = transvase(s, f, taille);
        close(f);
        if (rate) unlink(nom);
        dprintf(s, rate ? "ERR transfert interrompu\n" : "OK\n");
    } else if (sscanf(l, "GET %127s", nom) == 1) {
        int f = nom_sur(nom) ? open(nom, O_RDONLY | O_NOFOLLOW | O_NONBLOCK) : -1;
        if (f < 0 || fstat(f, &st) || !S_ISREG(st.st_mode) || st.st_size > MAXI) dprintf(s, "ERR fichier indisponible\n");
        else { dprintf(s, "OK %ld\n", (long)st.st_size); transvase(f, s, st.st_size); }
        if (f >= 0) close(f);
    } else dprintf(s, "ERR demande inconnue\n");
}
int cmd_uucpd(int ac, char **av)
{
    int port = PORT, i = 1;
    if (i + 1 < ac && !strcmp(av[i], "-p")) port = atoi(av[i + 1]), i += 2;
    const char *dossier = i < ac ? av[i++] : "/var/spool/uucppublic";
    if (i < ac || port <= 0 || port > 65535) { dprintf(2, "usage: uucpd [-p port] [dossier]\n"); return 2; }
    mkdir(dossier, 0755);
    if (chdir(dossier)) { perror(dossier); return 1; }
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 4)) { perror("uucpd"); return 1; }
    signal(SIGPIPE, SIG_IGN);
    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0) { if (errno == EINTR) continue; perror("uucpd: accept"); return 1; }
        sert(c);
        close(c);
    }
}
static int appelle(const char *machine, int port)
{
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    if (ip_lit(machine, (uint8_t *)&a.sin_addr)) { dprintf(2, "uucp: %s : adresse a.b.c.d attendue\n", machine); return -1; }
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0 || connect(s, (struct sockaddr *)&a, sizeof a)) { perror("uucp: connexion"); return -1; }
    return s;
}
int cmd_uucp(int ac, char **av)
{
    int port = PORT, i = 1;
    if (i + 1 < ac && !strcmp(av[i], "-p")) port = atoi(av[i + 1]), i += 2;
    char *de = i + 2 == ac ? av[i] : NULL, *vers = de ? av[i + 1] : NULL;
    char *d1 = de ? strchr(de, ':') : NULL, *d2 = vers ? strchr(vers, ':') : NULL;
    if (!de || !d1 == !d2) { dprintf(2, "usage: uucp [-p port] fichier machine:nom | machine:nom fichier\n"); return 2; }
    char l[256];
    struct stat st;
    signal(SIGPIPE, SIG_IGN);
    if (d2) {                                           /* envoi */
        *d2++ = 0;
        int f = open(de, O_RDONLY);
        if (f < 0 || fstat(f, &st) || !S_ISREG(st.st_mode)) { perror(de); return 1; }
        if (!*d2) d2 = strrchr(de, '/') ? strrchr(de, '/') + 1 : de;
        int s = appelle(vers, port);
        if (s < 0) return 1;
        dprintf(s, "PUT %s %ld\n", d2, (long)st.st_size);
        if (lit_ligne(s, l, sizeof l) || strcmp(l, "OK") || transvase(f, s, st.st_size) || lit_ligne(s, l, sizeof l) || strcmp(l, "OK")) {
            dprintf(2, "uucp: %s\n", !strncmp(l, "ERR ", 4) ? l + 4 : "transfert interrompu");
            return 1;
        }
        return 0;
    }
    *d1++ = 0;
    int s = appelle(de, port);
    long taille;
    if (s < 0) return 1;
    dprintf(s, "GET %s\n", d1);
    if (lit_ligne(s, l, sizeof l) || sscanf(l, "OK %ld", &taille) != 1) {
        dprintf(2, "uucp: %s\n", !strncmp(l, "ERR ", 4) ? l + 4 : "pas de reponse");
        return 1;
    }
    int f = open(vers, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0) { perror(vers); return 1; }
    if (transvase(s, f, taille)) { dprintf(2, "uucp: transfert interrompu\n"); unlink(vers); return 1; }
    return close(f) ? 1 : 0;
}
