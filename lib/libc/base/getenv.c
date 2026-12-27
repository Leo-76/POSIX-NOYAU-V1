static int env_index(const char *n)
{
    size_t l = strlen(n);
    for (int i = 0; environ[i]; i++) if (!strncmp(environ[i], n, l) && environ[i][l] == '=') return i;
    return -1;
}
char *getenv(const char *n) { int i = env_index(n); return i < 0 ? NULL : environ[i] + strlen(n) + 1; }
