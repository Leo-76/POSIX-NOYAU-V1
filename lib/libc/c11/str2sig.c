int str2sig(const char *s, int *n)
{
    char *f;
    long v;
    for (size_t i = 0; i < sizeof signaux / sizeof *signaux; i++) if (!strcmp(s, signaux[i].nom)) { *n = signaux[i].n; return 0; }
    if (!strcmp(s, "RTMIN")) { *n = SIGRTMIN; return 0; }
    if (!strcmp(s, "RTMAX")) { *n = SIGRTMAX; return 0; }
    if (!strncmp(s, "RTMIN+", 6) || !strncmp(s, "RTMAX-", 6)) {
        v = strtol(s + 6, &f, 10);
        if (*f || f == s + 6 || v <= 0 || v >= SIGRTMAX - SIGRTMIN) return -1;
        *n = s[4] == 'N' ? SIGRTMIN + v : SIGRTMAX - v;
        return 0;
    }
    v = strtol(s, &f, 10);
    if (!isdigit((unsigned char)*s) || *f || v < 1 || v > SIGRTMAX) return -1;
    *n = v;
    return 0;
}
