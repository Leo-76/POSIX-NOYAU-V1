int execvp(const char *f, char *const a[])
{
    if (strchr(f, '/')) return execv(f, a);
    const char *p = getenv("PATH"); if (!p) p = "/bin";
    int acces = 0;
    while (*p) {
        char t[PATH_MAX]; int n = 0;
        while (*p && *p != ':') { if (n < PATH_MAX - 2) t[n++] = *p; p++; }
        if (*p) p++;
        if (!n) t[n++] = '.';
        snprintf(t + n, sizeof t - n, "/%s", f);
        execv(t, a);
        if (errno == EACCES) acces = 1;
    }
    errno = acces ? EACCES : ENOENT;
    return -1;
}
