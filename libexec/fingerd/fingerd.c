/* fingerd : repond a une demande "finger" (RFC 1288) : qui est connecte, ou la fiche d'un compte.
   Sans option : une demande lue sur l'entree standard. -p port : ecoute en TCP, une connexion a la fois,
   sur 127.0.0.1 ; -a : sur toutes les adresses. Lance a la main seulement : il montre les noms de comptes.
   Les demandes a relayer (nom@machine) sont refusees. */
#include <libc.h>
#include <utmpx.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define DELAI 10                      /* secondes pour envoyer la demande */
#define PERSONNE 65534                /* identite prise apres avoir ouvert le port */

static int sessions(const char *nom, int sortie)
{
    struct utmpx *u;
    int n = 0;
    setutxent();
    while ((u = getutxent())) {
        if (u->ut_type != USER_PROCESS || (nom && strncmp(u->ut_user, nom, sizeof u->ut_user))) continue;
        dprintf(sortie, "%-16.32s sur %.32s\r\n", u->ut_user, u->ut_line);
        n++;
    }
    endutxent();
    return n;
}
static void repond(int entree, int sortie)
{
    char l[128];
    size_t n = 0;
    while (n < sizeof l - 1) {
        ssize_t k = read(entree, l + n, 1);
        if (k <= 0 || l[n] == '\n') break;
        n++;
    }
    l[n] = 0;
    char *nom = l;
    if (!strncmp(nom, "/W", 2)) nom += 2;
    while (*nom == ' ') nom++;
    nom[strcspn(nom, "\r ")] = 0;
    for (char *s = nom; *s; s++) if (*s <= ' ' || *s > '~') *s = '?';
    if (strchr(nom, '@')) { dprintf(sortie, "fingerd: relais refuse\r\n"); return; }
    if (!*nom) {
        if (!sessions(NULL, sortie)) dprintf(sortie, "personne n'est connecte\r\n");
        return;
    }
    struct passwd *p = getpwnam(nom);
    if (!p) { dprintf(sortie, "%s : utilisateur inconnu\r\n", nom); return; }
    dprintf(sortie, "Compte : %s\r\nNom    : %s\r\nDossier: %s\r\nShell  : %s\r\n", p->pw_name, p->pw_gecos, p->pw_dir, p->pw_shell);
    if (!sessions(p->pw_name, sortie)) dprintf(sortie, "pas connecte\r\n");
}

int main(int ac, char **av)
{
    int port = 0, partout = 0, c;
    while ((c = getopt(ac, av, "ap:")) != -1) {
        if (c == 'a') partout = 1;
        else if (c == 'p' && atoi(optarg) > 0 && atoi(optarg) < 65536) port = atoi(optarg);
        else goto usage;
    }
    if (optind != ac || (partout && !port)) goto usage;
    signal(SIGPIPE, SIG_IGN);
    if (!port) {
        alarm(DELAI);
        repond(0, 1);
        return 0;
    }
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(partout ? INADDR_ANY : INADDR_LOOPBACK);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 4)) { perror("fingerd"); return 1; }
    if (!geteuid() && (setgroups(0, NULL) || setgid(PERSONNE) || setuid(PERSONNE))) { perror("fingerd"); return 1; }
    for (;;) {
        int d = accept(s, NULL, NULL);
        if (d < 0) { if (errno == EINTR) continue; perror("fingerd: accept"); return 1; }
        /* un fils par demande : un client muet est coupe par alarm sans arreter le serveur */
        pid_t f = fork();
        if (!f) { close(s); alarm(DELAI); repond(d, d); _exit(0); }
        close(d);
        while (f > 0 && waitpid(f, NULL, 0) < 0 && errno == EINTR) { }
    }
usage:
    dprintf(2, "usage: fingerd [-p port [-a]]\n");
    return 2;
}
