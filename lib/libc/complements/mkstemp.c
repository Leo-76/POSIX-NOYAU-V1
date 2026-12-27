int mkstemp(char *m)
{
    size_t n = strlen(m);
    if (n < 6 || strcmp(m + n - 6, "XXXXXX")) { errno = EINVAL; return -1; }
    static unsigned compte;
    for (int essai = 0; essai < 100; essai++) {
        snprintf(m + n - 6, 7, "%03d%03u", (int)(getpid() % 1000), compte++ % 1000);
        int f = open(m, O_RDWR | O_CREAT | O_EXCL, 0600);
        if (f >= 0 || errno != EEXIST) return f;
    }
    return -1;
}
