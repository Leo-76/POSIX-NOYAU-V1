/* wall write who mail quot calendar cc egrep fgrep tar crypt */
#include "v7outils.h"
#include <pwd.h>
#include <utmpx.h>
#include <ftw.h>

static const char *moi_meme(void)
{
    struct passwd *p = getpwuid(getuid());
    return p ? p->pw_name : "?";
}
/* les terminaux ouverts : la console et les pseudo-terminaux que leur maitre tient */
static int envoie(const char *chemin, const char *texte)
{
    struct stat st;
    if (stat(chemin, &st) || !(st.st_mode & 022)) return -1;          /* mesg n */
    int fd = open(chemin, O_WRONLY | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) return -1;
    ssize_t n = write(fd, texte, strlen(texte));
    close(fd);
    return n < 0 ? -1 : 0;
}
static char *tout_lire(FILE *f)
{
    char *t = NULL;
    size_t n = 0, k;
    do { t = plus(t, n + 4097); k = fread(t + n, 1, 4096, f); n += k; } while (k);
    t[n] = 0;
    return t;
}
COMMANDE(wall)
{
    FILE *f = ac > 1 ? fopen(av[1], "r") : stdin;
    if (!f) { perror(av[1]); return 1; }
    char *corps = tout_lire(f), *message = plus(NULL, strlen(corps) + 128);
    snprintf(message, strlen(corps) + 128, "\nMessage a tous de %s :\n%s", moi_meme(), corps);
    int recus = !envoie("/dev/console", message);
    for (int i = 0; i < 8; i++) {
        char nom[16];
        snprintf(nom, sizeof nom, "/dev/pts/%d", i);
        recus += !envoie(nom, message);
    }
    return !recus;
}
COMMANDE(write)
{
    if (ac != 2) { dprintf(2, "usage: write terminal   (console, pts/0 ...)\n"); return 2; }
    char nom[64], *t = NULL, l[512];
    size_t n = 0;
    snprintf(nom, sizeof nom, "%s%s", av[1][0] == '/' ? "" : "/dev/", av[1]);
    snprintf(l, sizeof l, "\nMessage de %s :\n", moi_meme());
    if (envoie(nom, l)) { dprintf(2, "write: %s : terminal ferme, ou messages refuses\n", nom); return 1; }
    while (ligne(stdin, &t, &n)) { snprintf(l, sizeof l, "%.500s\n", t); if (envoie(nom, l)) return 1; }
    envoie(nom, "(fin du message)\n");
    return 0;
}
COMMANDE(who)
{
    (void)ac; (void)av;
    struct utmpx *u;
    int vus = 0;
    setutxent();
    while ((u = getutxent())) {
        if (u->ut_type != USER_PROCESS) continue;
        time_t t = u->ut_tv.tv_sec;
        char d[32];
        strftime(d, sizeof d, "%Y-%m-%d %H:%M", localtime(&t));
        printf("%-12s %-12s %s\n", u->ut_user, u->ut_line, d);
        vus++;
    }
    endutxent();
    if (!vus) {                                           /* aucune session notee : au moins soi */
        const char *tn = isatty(0) ? ttyname(0) : NULL;
        printf("%-12s %s\n", moi_meme(), tn ? tn + 5 : "?");
    }
    return 0;
}

/* mail destinataire... : depose dans /var/mail ; mail [-f boite] : lit sa boite */
static int lis_boite(const char *chemin)
{
    FILE *f = fopen(chemin, "r");
    if (!f) { puts("Pas de courrier."); return 1; }
    int c, n = 0;
    while ((c = getc(f)) != EOF) putchar(c), n++;
    fclose(f);
    if (!n) puts("Pas de courrier.");
    return !n;
}
COMMANDE(mail)
{
    char boite[128];
    if (ac == 3 && !strcmp(av[1], "-f")) return lis_boite(av[2]);
    if (ac == 2 && !strcmp(av[1], "-d")) {
        snprintf(boite, sizeof boite, "/var/mail/%s", moi_meme());
        return truncate(boite, 0) ? 1 : 0;
    }
    if (ac == 1) { snprintf(boite, sizeof boite, "/var/mail/%s", moi_meme()); return lis_boite(boite); }
    if (av[1][0] == '-') { dprintf(2, "usage: mail [destinataire... | -f boite | -d]\n"); return 2; }
    char *corps = tout_lire(stdin), date[64];
    time_t t = time(NULL);
    strftime(date, sizeof date, "%Y-%m-%d %H:%M", localtime(&t));
    int rendu = 0;
    for (int i = 1; i < ac; i++) {
        struct passwd *p = getpwnam(av[i]);
        if (!p) { dprintf(2, "mail: %s : inconnu\n", av[i]); rendu = 1; continue; }
        uid_t uid = p->pw_uid;
        snprintf(boite, sizeof boite, "/var/mail/%s", av[i]);
        int fd = open(boite, O_WRONLY | O_APPEND | O_CREAT, 0600);
        if (fd < 0) { perror(boite); rendu = 1; continue; }
        if (!geteuid()) chown(boite, uid, (gid_t)-1);
        dprintf(fd, "De %s, le %s\n\n", moi_meme(), date);
        /* une ligne du message ne doit pas passer pour un nouvel en-tete */
        for (const char *s = corps; *s; ) {
            const char *fin = strchr(s, '\n');
            size_t k = fin ? (size_t)(fin - s + 1) : strlen(s);
            if (!strncmp(s, "De ", 3)) write(fd, ">", 1);
            write(fd, s, k);
            s += k;
        }
        dprintf(fd, "\n");
        close(fd);
    }
    return rendu;
}

/* quot : blocs de 512 octets occupes par proprietaire */
static struct { uid_t uid; long blocs, fichiers; } proprios[64];
static int nb_proprios;
static int compte(const char *chemin, const struct stat *st, int genre, struct FTW *f)
{
    (void)chemin; (void)genre; (void)f;
    int i = 0;
    while (i < nb_proprios && proprios[i].uid != st->st_uid) i++;
    if (i == nb_proprios) { if (i == 64) return 0; proprios[nb_proprios++].uid = st->st_uid; }
    proprios[i].blocs += ((st->st_size + 511) / 512);
    proprios[i].fichiers++;
    return 0;
}
COMMANDE(quot)
{
    const char *d = ac > 1 ? av[1] : ".";
    if (nftw(d, compte, 16, FTW_PHYS)) { perror(d); return 1; }
    for (int i = 0; i < nb_proprios; i++) {
        struct passwd *p = getpwuid(proprios[i].uid);
        char n[16];
        snprintf(n, sizeof n, "%u", (unsigned)proprios[i].uid);
        printf("%8ld %6ld %s\n", proprios[i].blocs, proprios[i].fichiers, p ? p->pw_name : n);
    }
    return 0;
}

/* calendar : les lignes du fichier "calendar" qui citent aujourd'hui ou demain (MM/JJ ou AAAA-MM-JJ) */
COMMANDE(calendar)
{
    time_t t = time(NULL);
    const char *fichier = "calendar";
    int i = 1;
    for (; i + 1 < ac; i += 2) {
        if (!strcmp(av[i], "-f")) fichier = av[i + 1];
        else if (!strcmp(av[i], "-d")) {
            struct tm m = { 0 };
            char *p = av[i + 1];
            m.tm_year = strtol(p, &p, 10) - 1900; if (*p == '-') p++;
            m.tm_mon = strtol(p, &p, 10) - 1; if (*p == '-') p++;
            m.tm_mday = strtol(p, &p, 10); m.tm_hour = 12;
            if (*p || m.tm_mon < 0 || m.tm_mon > 11 || m.tm_mday < 1) break;
            t = mktime(&m);
        } else break;
    }
    if (i < ac) { dprintf(2, "usage: calendar [-f fichier] [-d AAAA-MM-JJ]\n"); return 2; }
    char cle[4][12], *l = NULL;
    for (int j = 0; j < 2; j++) {
        time_t u = t + j * 86400;
        struct tm *m = localtime(&u);
        strftime(cle[2 * j], 12, "%m/%d", m);
        strftime(cle[2 * j + 1], 12, "%Y-%m-%d", m);
    }
    FILE *f = fopen(fichier, "r");
    if (!f) { perror(fichier); return 1; }
    size_t n = 0;
    while (ligne(f, &l, &n))
        for (int j = 0; j < 4; j++) if (strstr(l, cle[j])) { puts(l); break; }
    fclose(f);
    return 0;
}

/* les noms anciens d'outils qui existent : on leur passe la main */
static int passe(const char *prog, const char *option, int ac, char **av)
{
    char **v = plus(NULL, (ac + 2) * sizeof *v);
    int n = 0;
    v[n++] = (char *)prog;
    if (option) v[n++] = (char *)option;
    for (int i = 1; i < ac; i++) v[n++] = av[i];
    v[n] = NULL;
    execvp(prog, v);
    perror(prog);
    return 127;
}
COMMANDE(cc) { return passe("c17", NULL, ac, av); }
COMMANDE(egrep) { return passe("grep", "-E", ac, av); }
COMMANDE(fgrep) { return passe("grep", "-F", ac, av); }
/* tar {c|x|t}[v][f archive] fichiers : pax au format ustar */
COMMANDE(tar)
{
    const char *cle = ac > 1 ? av[1] + (av[1][0] == '-') : "", *archive = NULL;
    int i = 2;
    if (strchr(cle, 'f') && i < ac) archive = av[i++];
    int mode = strchr(cle, 'c') ? 'w' : strchr(cle, 'x') ? 'r' : strchr(cle, 't') ? 'l' : 0;
    if (!mode || (strchr(cle, 'f') && !archive)) { dprintf(2, "usage: tar {c|x|t}[v][f archive] [fichier...]\n"); return 2; }
    char **v = plus(NULL, (ac + 8) * sizeof *v);
    int n = 0;
    v[n++] = "pax";
    if (mode == 'w') v[n++] = "-w", v[n++] = "-x", v[n++] = "ustar";
    if (mode == 'r') v[n++] = "-r";
    if (strchr(cle, 'v')) v[n++] = "-v";
    if (archive && strcmp(archive, "-")) v[n++] = "-f", v[n++] = (char *)archive;
    while (i < ac) v[n++] = av[i++];
    v[n] = NULL;
    execvp("pax", v);
    perror("pax");
    return 127;
}

/* crypt : un rotor de 256 positions regle par le mot de passe. La meme commande chiffre et dechiffre.
   Cela ne protege de rien de serieux ; voir chiffre. */
COMMANDE(crypt)
{
    const char *mot = ac > 1 ? av[1] : getpass("Mot de passe : ");
    if (ac > 2 || !*mot) { dprintf(2, "usage: crypt [mot]\n"); return 2; }
    unsigned char rotor[256], retour[256], miroir[256];
    unsigned long g = 2166136261u;
    for (const char *p = mot; *p; p++) g = (g ^ (unsigned char)*p) * 16777619u;
    for (int i = 0; i < 256; i++) rotor[i] = i;
    for (int i = 255; i > 0; i--) {
        g = g * 6364136223846793005UL + 1442695040888963407UL;
        int j = (g >> 33) % (i + 1);
        unsigned char t = rotor[i]; rotor[i] = rotor[j]; rotor[j] = t;
    }
    for (int i = 0; i < 256; i++) retour[rotor[i]] = i, miroir[i] = 255 - i;
    int c;
    for (unsigned long pos = 0; (c = getchar()) != EOF; pos++) {
        int d = (pos + (pos >> 8) * 7) & 255;
        c = rotor[(c + d) & 255];
        c = miroir[c];
        c = (retour[c] - d) & 255;
        putchar(c);
    }
    return 0;
}
