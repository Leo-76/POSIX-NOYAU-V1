/* install [-c] [-m mode] [-o proprietaire] [-g groupe] source cible
   install ... source... dossier
   install -d [-m mode] dossier...
   Copie par un fichier voisin puis renommage : la cible n'est jamais a moitie ecrite. */
#include <libc.h>
#include <pwd.h>
#include <grp.h>

static mode_t mode = 0755;
static uid_t proprio = (uid_t)-1;
static gid_t groupe = (gid_t)-1;

static int usage(void)
{
    dprintf(2, "usage: install [-cd] [-m mode_octal] [-o proprietaire] [-g groupe] source... cible\n");
    return 2;
}

static int dossiers(const char *chemin)
{
    char p[PATH_MAX];
    if (strlen(chemin) >= sizeof p) { errno = ENAMETOOLONG; return -1; }
    strcpy(p, chemin);
    for (int i = 1; p[i]; i++)
        if (p[i] == '/') {
            p[i] = 0;
            if (mkdir(p, 0755) && errno != EEXIST) return -1;
            p[i] = '/';
        }
    if (mkdir(p, 0755) && errno != EEXIST) return -1;
    return chmod(p, mode) || ((proprio != (uid_t)-1 || groupe != (gid_t)-1) && chown(p, proprio, groupe)) ? -1 : 0;
}

static int copie(const char *source, const char *cible)
{
    char tmp[PATH_MAX], t[4096];
    struct stat s;
    int e = open(source, O_RDONLY);
    if (e < 0 || fstat(e, &s) || S_ISDIR(s.st_mode)) {
        dprintf(2, "install: %s : illisible ou dossier\n", source);
        if (e >= 0) close(e);
        return 1;
    }
    snprintf(tmp, sizeof tmp, "%s.inst%d", cible, (int)getpid());
    int d = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (d < 0) { perror(tmp); close(e); return 1; }
    ssize_t n;
    while ((n = read(e, t, sizeof t)) > 0) if (write(d, t, n) != n) { n = -1; break; }
    /* le proprietaire avant le mode : chown retire les bits set-uid */
    int faux = n < 0 || ((proprio != (uid_t)-1 || groupe != (gid_t)-1) && fchown(d, proprio, groupe)) || fchmod(d, mode);
    close(e);
    if (close(d) || faux || rename(tmp, cible)) { perror(cible); unlink(tmp); return 1; }
    return 0;
}

int main(int ac, char **av)
{
    int c, faire_dossiers = 0;
    while ((c = getopt(ac, av, "cdm:o:g:")) != -1) {
        char *f;
        if (c == 'd') faire_dossiers = 1;
        else if (c == 'm') {
            mode = strtol(optarg, &f, 8);
            if (*f || f == optarg || mode > 07777) return usage();
        } else if (c == 'o') {
            struct passwd *p = getpwnam(optarg);
            if (!p) { dprintf(2, "install: compte inconnu : %s\n", optarg); return 1; }
            proprio = p->pw_uid;
        } else if (c == 'g') {
            struct group *g = getgrnam(optarg);
            if (!g) { dprintf(2, "install: groupe inconnu : %s\n", optarg); return 1; }
            groupe = g->gr_gid;
        } else if (c != 'c') return usage();
    }
    int rendu = 0, n = ac - optind;
    if (faire_dossiers) {
        if (!n) return usage();
        for (int i = optind; i < ac; i++) if (dossiers(av[i])) { perror(av[i]); rendu = 1; }
        return rendu;
    }
    if (n < 2) return usage();
    const char *cible = av[ac - 1];
    struct stat s;
    int dossier = !stat(cible, &s) && S_ISDIR(s.st_mode);
    if (n > 2 && !dossier) return usage();
    for (int i = optind; i < ac - 1; i++) {
        char p[PATH_MAX];
        const char *base = strrchr(av[i], '/');
        if (dossier) snprintf(p, sizeof p, "%s/%s", cible, base ? base + 1 : av[i]);
        rendu |= copie(av[i], dossier ? p : cible);
    }
    return rendu;
}
