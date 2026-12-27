char *mkdtemp(char *modele)
{
    static const char lettres[] = "abcdefghijklmnopqrstuvwxyz0123456789";
    size_t n = strlen(modele);
    if (n < 6 || strcmp(modele + n - 6, "XXXXXX")) { errno = EINVAL; return NULL; }
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    unsigned long v = (unsigned long)t.tv_nsec ^ (unsigned long)getpid() << 16;
    for (int essai = 0; essai < 100; essai++) {
        unsigned long x = v += 2654435761u;
        for (int i = 6; i; i--, x /= 36) modele[n - i] = lettres[x % 36];
        if (!mkdir(modele, 0700)) return modele;
        if (errno != EEXIST) return NULL;
    }
    return NULL;
}
