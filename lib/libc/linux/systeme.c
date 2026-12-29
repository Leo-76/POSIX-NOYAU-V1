int sysinfo(struct sysinfo *s) { return (int)A(sysinfo, s, 0, 0, 0, 0); }
/* les noms de la machine et du domaine passent par sysctl */
static int nom_pose(const char *cle, const char *nom, size_t n)
{
    struct sysctl_val v = { .nom = "" };
    char t[32];
    if (n >= sizeof t) { errno = EINVAL; return -1; }
    memcpy(t, nom, n); t[n] = 0;
    strcpy(v.nom, cle);
    return (int)A(sysctl, &v, -1, t, 0, 0);
}
int sethostname(const char *nom, size_t n) { return nom_pose("kern.hostname", nom, n); }
int setdomainname(const char *nom, size_t n) { return nom_pose("kern.domainname", nom, n); }
int getdomainname(char *nom, size_t n)
{
    struct sysctl_val v = { .nom = "kern.domainname" };
    if (A(sysctl, &v, -1, 0, 0, 0)) return -1;
    if (strlen(v.val) >= n) { errno = EINVAL; return -1; }
    strcpy(nom, v.val);
    return 0;
}
int settimeofday(const struct timeval *t, const void *fuseau)
{
    if (fuseau || !t || t->tv_usec < 0 || t->tv_usec >= 1000000) { errno = EINVAL; return -1; }
    struct timespec s = { t->tv_sec, t->tv_usec * 1000 };
    return (int)A(clock_settime, 0, &s, 0, 0, 0);
}
