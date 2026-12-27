static int fait_logger(int ac, char **av)
{
    char m[400]; size_t n = 0; m[0] = 0;
    for (int i = 1; i < ac && n < sizeof m - 1; i++) n += snprintf(m + n, sizeof m - n, "%s%s", i > 1 ? " " : "", av[i]);
    struct passwd *p = getpwuid(getuid());
    openlog(p ? p->pw_name : "logger", 0, LOG_USER);
    syslog(LOG_NOTICE, "%s", m);
    return 0;
}
