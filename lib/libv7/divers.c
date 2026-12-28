#include <v7.h>
#include <pwd.h>

int getw(FILE *f) { int v; return fread(&v, sizeof v, 1, f) == 1 ? v : EOF; }
int putw(int v, FILE *f) { return fwrite(&v, sizeof v, 1, f) == 1 ? 0 : EOF; }

/* lit un mot de passe sans echo, sur le terminal s'il y en a un */
char *getpass(const char *invite)
{
    static char mot[128];
    int fd = open("/dev/tty", O_RDWR), entree = fd < 0 ? 0 : fd;
    struct termios avant, sans;
    int regle = !tcgetattr(entree, &avant);
    if (regle) { sans = avant; sans.c_lflag &= ~(ECHO | ECHONL); tcsetattr(entree, TCSAFLUSH, &sans); }
    dprintf(fd < 0 ? 2 : fd, "%s", invite);
    size_t n = 0;
    char c;
    while (read(entree, &c, 1) == 1 && c != '\n') if (n < sizeof mot - 1) mot[n++] = c;
    mot[n] = 0;
    if (regle) { tcsetattr(entree, TCSAFLUSH, &avant); dprintf(fd < 0 ? 2 : fd, "\n"); }
    if (fd >= 0) close(fd);
    return mot;
}
/* la ligne de /etc/passwd du numero ; la place offerte doit suffire (256 octets) */
int getpw(int uid, char *ligne)
{
    struct passwd *p = getpwuid(uid);
    if (!p) return 1;
    snprintf(ligne, 256, "%s:%s:%u:%u:%s:%s:%s", p->pw_name, "x", (unsigned)p->pw_uid, (unsigned)p->pw_gid,
             "", p->pw_dir, p->pw_shell);
    return 0;
}
/* remplace les X de la fin par un nom qui n'existe pas. mkstemp est plus sur. */
char *mktemp(char *m)
{
    size_t n = strlen(m), k = 0;
    while (k < n && m[n - 1 - k] == 'X') k++;
    unsigned long v = getpid();
    for (int essai = 0; k && essai < 1000; essai++, v += 7919) {
        unsigned long x = v;
        for (size_t i = 0; i < k; i++, x /= 36) m[n - 1 - i] = "0123456789abcdefghijklmnopqrstuvwxyz"[x % 36];
        struct stat st;
        if (lstat(m, &st)) return m;
    }
    m[0] = 0;
    return m;
}
char *index(const char *s, int c) { return strchr(s, c); }
char *rindex(const char *s, int c) { return strrchr(s, c); }
int stime(const time_t *t)
{
    struct timespec ts = { *t, 0 };
    return clock_settime(CLOCK_REALTIME, &ts);
}
int ftime(struct timeb *t)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts)) return -1;
    t->time = ts.tv_sec; t->millitm = ts.tv_nsec / 1000000; t->timezone = 0; t->dstflag = 0;
    return 0;
}
int ttyslot(void) { for (int i = 0; i < 3; i++) if (isatty(i)) return i + 1; return 0; }
