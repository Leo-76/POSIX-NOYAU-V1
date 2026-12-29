/* mail.local [-f expediteur] nom... : depose le message lu sur l'entree standard dans /var/mail/nom,
   sous la forme que mailx relit. Reserve a root (les demons), qui seul ecrit dans /var/mail. */
#include <libc.h>

#define MAXI (256 * 1024)

/* tout le message en memoire, les lignes "De " protegees, pour l'ecrire d'un seul coup */
static char texte[MAXI + 1024];
static size_t n;

static int ajoute(const char *s, size_t k)
{
    if (k > MAXI - n) return -1;
    memcpy(texte + n, s, k);
    n += k;
    return 0;
}

int main(int ac, char **av)
{
    const char *de = "root";
    int c;
    while ((c = getopt(ac, av, "f:")) != -1) {
        if (c != 'f') goto usage;
        de = optarg;
    }
    if (optind >= ac) goto usage;
    if (geteuid()) { dprintf(2, "mail.local: reserve a root\n"); return 77; }
    if (strpbrk(de, "\r\n")) goto usage;
    char date[64], ligne[1024];
    time_t t = time(NULL);
    strftime(date, sizeof date, "%Y-%m-%d %H:%M", localtime(&t));
    n = snprintf(texte, 256, "De %.64s, le %s\n\n", de, date);
    int debut = 1;
    while (fgets(ligne, sizeof ligne, stdin)) {
        size_t k = strlen(ligne);
        if ((debut && !strncmp(ligne, "De ", 3) && ajoute(">", 1)) || ajoute(ligne, k)) goto trop;
        debut = k && ligne[k - 1] == '\n';
    }
    if ((!debut && ajoute("\n", 1)) || ajoute("\n", 1)) goto trop;

    int rendu = 0;
    for (int i = optind; i < ac; i++) {
        struct passwd *p = getpwnam(av[i]);
        if (!p) { dprintf(2, "mail.local: %s : utilisateur inconnu\n", av[i]); rendu = 67; continue; }
        char boite[PATH_MAX];
        snprintf(boite, sizeof boite, "/var/mail/%s", p->pw_name);
        int f = open(boite, O_WRONLY | O_APPEND | O_CREAT | O_NOFOLLOW, 0600);
        if (f < 0 || fchown(f, p->pw_uid, p->pw_gid) || write(f, texte, n) != (ssize_t)n) {
            dprintf(2, "mail.local: %s : %s\n", boite, strerror(errno));
            rendu = 73;
        }
        if (f >= 0) close(f);
    }
    return rendu;
trop:
    dprintf(2, "mail.local: message trop long (%d octets au plus)\n", MAXI);
    return 65;
usage:
    dprintf(2, "usage: mail.local [-f expediteur] nom...\n");
    return 64;
}
