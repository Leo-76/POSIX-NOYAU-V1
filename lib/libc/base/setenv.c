int setenv(const char *n, const char *v, int ecrase)
{
    int i = env_index(n), nb = 0;
    if (i >= 0 && !ecrase) return 0;
    char *s = malloc(strlen(n) + strlen(v) + 2);
    if (!s) return -1;
    strcpy(s, n); strcat(s, "="); strcat(s, v);
    if (i >= 0) { environ[i] = s; return 0; }
    while (environ[nb]) nb++;
    char **e = malloc((nb + 2) * sizeof *e);
    if (!e) return -1;
    memcpy(e, environ, nb * sizeof *e); e[nb] = s; e[nb + 1] = NULL; environ = e;
    return 0;
}
