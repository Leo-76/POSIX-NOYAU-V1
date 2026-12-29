/* au collecteur (syslogd) s'il ecoute sur /dev/log ; 0 s'il a pris le message */
static int au_collecteur(int priorite, const char *l, size_t n)
{
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    strcpy(a.sun_path, "/dev/log");
    char m[528];
    int k = snprintf(m, sizeof m, "<%d>%.*s", priorite, (int)n, l);
    int s = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (s < 0) return -1;
    int r = connect(s, (struct sockaddr *)&a, sizeof a) || send(s, m, k, 0) != k;
    close(s);
    return r ? -1 : 0;
}
void syslog(int priorite, const char *format, ...)
{
    int err = errno;
    if (!(masque & LOG_MASK(priorite & 7))) return;
    char f[256], l[512]; size_t k = 0;
    for (const char *p = format; *p && k < sizeof f - 64; p++) {      /* %m : message de errno */
        if (*p == '%' && p[1] == 'm') {
            for (const char *s = strerror(err); *s && k < sizeof f - 2; s++) { if (*s == '%') f[k++] = '%'; f[k++] = *s; }
            p++;
        } else { f[k++] = *p; if (*p == '%' && p[1]) f[k++] = *++p; }
    }
    f[k] = 0;
    time_t t = time(0);
    int n = strftime(l, 64, "%b %e %H:%M:%S ", localtime(&t));
    n += snprintf(l + n, sizeof l - n, "%.64s", nom_journal ? nom_journal : "journal");   /* nom borne : l reste assez grand */
    if (options_journal & LOG_PID) n += snprintf(l + n, sizeof l - n, "[%d]", (int)getpid());
    n += snprintf(l + n, sizeof l - n, ": ");
    va_list a; va_start(a, format); n += vsnprintf(l + n, sizeof l - n - 1, f, a); va_end(a);
    if (n > (int)sizeof l - 2) n = sizeof l - 2;
    int complete = (priorite & 7) | (priorite & ~7 ? priorite & ~7 : origine);
    if (!au_collecteur(complete, l, n)) { errno = err; return; }
    l[n++] = '\n';
    int d = open("/var/log/messages", O_WRONLY | O_APPEND);
    if (d < 0 && (options_journal & LOG_CONS)) d = open("/dev/console", O_WRONLY);
    if (d >= 0) { write(d, l, n); close(d); }
    errno = err;
}
