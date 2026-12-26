/* Les utilitaires reunis en un programme : le nom sous lequel il est appele choisit la commande */
#include <libc.h>
static int erreur;
static void echec(const char *s) { perror(s); erreur = 1; }
static void copie_flux(int e, int s) { char b[4096]; ssize_t n; while ((n = read(e, b, sizeof b)) > 0) if (write(s, b, n) != n) { echec("ecriture"); break; } if (n < 0) echec("lecture"); }
static void droits(mode_t m, char *d)
{
    d[0] = S_ISDIR(m) ? 'd' : S_ISCHR(m) ? 'c' : S_ISFIFO(m) ? 'p' : '-';
    for (int i = 0; i < 9; i++) d[i + 1] = (m & (0400 >> i)) ? "rwx"[i % 3] : '-';
    if (m & S_ISUID) d[3] = 's';
    if (m & S_ISVTX) d[9] = 't';
    d[10] = 0;
}
static void ls(const char *p, int lng, int tout)
{
    struct stat s;
    if (stat(p, &s)) { echec(p); return; }
    DIR *d = S_ISDIR(s.st_mode) ? opendir(p) : 0;
    struct dirent *e = 0; static char noms[256][NAME_MAX + 1]; int n = 0;
    if (d) {
        while (n < 256 && (e = readdir(d))) {
            if (e->d_name[0] == '.' && !tout) continue;
            int i = n++;
            while (i && strcmp(noms[i - 1], e->d_name) > 0) { strcpy(noms[i], noms[i - 1]); i--; }
            strcpy(noms[i], e->d_name);
        }
        closedir(d);
    } else { snprintf(noms[0], sizeof noms[0], "%s", p); n = 1; }
    for (int i = 0; i < n; i++) {
        if (!lng) { puts(noms[i]); continue; }
        char t[PATH_MAX], dr[11];
        snprintf(t, sizeof t, d ? "%s/%s" : "%s", d ? p : noms[i], noms[i]);
        if (stat(t, &s)) { echec(t); continue; }
        droits(s.st_mode, dr);
        printf("%s %2u %4u %4u %7ld %s\n", dr, s.st_nlink, s.st_uid, s.st_gid, s.st_size, noms[i]);
    }
}
#include "outils.h"
int main(int ac, char **av)
{
    const char *c = strrchr(av[0], '/'); c = c ? c + 1 : av[0];
    if (!strcmp(c, "boite") && ac > 1) { av++; ac--; c = av[0]; }
#define EST(x) (!strcmp(c, x))
    /* sortie par ligne sur un terminal, par blocs vers un fichier ou un tube */
    int r = fait_outil(c, ac, av);
    if (r >= 0) { fflush(stdout); return r; }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (EST("true")) return 0;
    if (EST("false")) return 1;
    if (EST("echo")) {
        int i = 1, nl = 1;
        if (ac > 1 && !strcmp(av[1], "-n")) nl = 0, i++;
        for (int premier = i; i < ac; i++) { if (i > premier) write(1, " ", 1); write(1, av[i], strlen(av[i])); }
        if (nl) write(1, "\n", 1);
    } else if (EST("cat")) {
        if (ac == 1) copie_flux(0, 1);
        for (int i = 1; i < ac; i++) { int f = open(av[i], O_RDONLY); if (f < 0) { echec(av[i]); continue; } copie_flux(f, 1); close(f); }
    } else if (EST("ls")) {
        int lng = 0, tout = 0, i = 1;
        for (; i < ac && av[i][0] == '-'; i++) { lng |= !!strchr(av[i], 'l'); tout |= !!strchr(av[i], 'a'); }
        if (i == ac) ls(".", lng, tout);
        for (; i < ac; i++) ls(av[i], lng, tout);
    } else if (EST("pwd")) { char d[PATH_MAX]; if (getcwd(d, sizeof d)) puts(d); else echec("pwd"); }
    else if (EST("mkdir")) { for (int i = 1; i < ac; i++) if (mkdir(av[i], 0777)) echec(av[i]); }
    else if (EST("rmdir")) { for (int i = 1; i < ac; i++) if (rmdir(av[i])) echec(av[i]); }
    else if (EST("rm")) { for (int i = 1; i < ac; i++) if (unlink(av[i])) echec(av[i]); }
    else if (EST("mkfifo")) { for (int i = 1; i < ac; i++) if (mkfifo(av[i], 0666)) echec(av[i]); }
    else if (EST("touch")) { for (int i = 1; i < ac; i++) { if (utime(av[i], 0)) { int f = open(av[i], O_WRONLY | O_CREAT, 0666); if (f < 0) echec(av[i]); else close(f); } } }
    else if (EST("mv") && ac == 3) { if (rename(av[1], av[2])) echec("mv"); }
    else if (EST("ln") && ac == 3) { if (link(av[1], av[2])) echec("ln"); }
    else if (EST("cp") && ac == 3) {
        struct stat s;
        int e = open(av[1], O_RDONLY);
        if (e < 0 || fstat(e, &s)) { echec(av[1]); return 1; }
        int f = open(av[2], O_WRONLY | O_CREAT | O_TRUNC, s.st_mode & 0777);
        if (f < 0) { echec(av[2]); return 1; }
        copie_flux(e, f);
    } else if (EST("chmod") && ac > 2) { for (int i = 2; i < ac; i++) if (chmod(av[i], strtol(av[1], 0, 8))) echec(av[i]); }
    else if (EST("wc")) {
        int i = 1, choix = 0;
        for (; i < ac && av[i][0] == '-' && av[i][1]; i++)
            for (char *p = av[i] + 1; *p; p++) choix |= *p == 'l' ? 1 : *p == 'w' ? 2 : *p == 'c' ? 4 : 0;
        int f = i < ac ? open(av[i], O_RDONLY) : 0; char b[512]; ssize_t n; long v[3] = { 0 }; int dans = 0;
        if (f < 0) { echec(av[i]); return 1; }
        while ((n = read(f, b, sizeof b)) > 0) for (int k = 0; k < n; k++, v[2]++) {
            v[0] += b[k] == '\n';
            if (isspace(b[k])) dans = 0; else if (!dans) dans = 1, v[1]++;
        }
        if (!choix) choix = 7;
        for (int k = 0, deja = 0; k < 3; k++) if (choix & (1 << k)) printf(deja++ ? " %ld" : "%ld", v[k]);
        printf("\n");
    } else if (EST("head")) {
        int max = 10, i = 1; if (ac > 2 && !strcmp(av[1], "-n")) max = atoi(av[2]), i = 3;
        else if (ac > 1 && av[1][0] == '-' && av[1][1]) max = atoi(av[1] + (av[1][1] == 'n' ? 2 : 1)), i = 2;
        int f = i < ac ? open(av[i], O_RDONLY) : 0; char x;
        if (f < 0) { echec(av[i]); return 1; }
        while (max > 0 && read(f, &x, 1) == 1) { write(1, &x, 1); if (x == '\n') max--; }
    } else if (EST("env")) { for (int i = 0; environ[i]; i++) puts(environ[i]); }
    else if (EST("id")) printf("uid=%u gid=%u euid=%u egid=%u\n", getuid(), getgid(), geteuid(), getegid());
    else if (EST("uname")) {
        int choix = 0;
        for (int i = 1; i < ac; i++) {
            if (av[i][0] != '-' || !av[i][1]) { dprintf(2, "usage: uname [-asnrvm]\n"); return 1; }
            for (char *p = av[i] + 1; *p; p++) {
                const char *o = strchr("snrvm", *p);
                if (*p == 'a') choix = 31;
                else if (o) choix |= 1 << (o - "snrvm");
                else { dprintf(2, "usage: uname [-asnrvm]\n"); return 1; }
            }
        }
        struct utsname u; uname(&u);
        const char *v[] = { u.sysname, u.nodename, u.release, u.version, u.machine };
        if (!choix) choix = 1;
        for (int k = 0, deja = 0; k < 5; k++) if (choix & (1 << k)) printf(deja++ ? " %s" : "%s", v[k]);
        printf("\n");
    }
    else if (EST("sleep") && ac > 1) sleep(atoi(av[1]));
    else if (EST("kill") && ac > 1) {
        int s = SIGTERM, i = 1;
        if (av[1][0] == '-') {
            static const struct { const char *n; int s; } noms[] = { { "HUP", SIGHUP }, { "INT", SIGINT }, { "QUIT", SIGQUIT }, { "KILL", SIGKILL }, { "USR1", SIGUSR1 },
                { "USR2", SIGUSR2 }, { "PIPE", SIGPIPE }, { "ALRM", SIGALRM }, { "TERM", SIGTERM }, { "CONT", SIGCONT }, { "STOP", SIGSTOP }, { "TSTP", SIGTSTP } };
            const char *n = av[1] + 1; i = 2;
            if (!strcmp(n, "s") && ac > 2) n = av[2], i = 3;
            s = isdigit(*n) ? atoi(n) : -1;
            for (int k = 0; s < 0 && k < 12; k++) if (!strcmp(n, noms[k].n)) s = noms[k].s;
        }
        for (; i < ac; i++) if (kill(atoi(av[i]), s)) echec(av[i]);
    } else if (EST("free")) {
        struct meminfo m; syscall(SYS_meminfo, (long)&m, 0, 0);
        printf("pages libres %lu/%lu, processus %lu, inodes %lu, fichiers ouverts %lu\n", m.pages_libres, m.pages_totales, m.procs, m.inodes, m.fichiers);
    } else if (EST("su") && ac > 1) {
        if (setgid(atoi(av[1])) || setuid(atoi(av[1]))) { echec("su"); return 1; }
        execlp("sh", "sh", (char *)0); echec("sh");
    } else if (EST("arret")) { syscall(SYS_arret, 0, 0, 0); echec("arret"); }
    else { dprintf(2, "%s: usage invalide ou commande inconnue\n", c); return 2; }
    return erreur;
}
