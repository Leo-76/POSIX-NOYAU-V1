/* la recherche suit le PATH du processus appelant */
int posix_spawnp(pid_t *pid, const char *fichier, const posix_spawn_file_actions_t *a, const posix_spawnattr_t *at, char *const argv[], char *const envp[])
{
    if (strchr(fichier, '/')) return lance(pid, fichier, a, at, argv, envp, 0);
    const char *p = getenv("PATH"); if (!p) p = "/bin";
    while (*p) {
        char t[PATH_MAX]; int n = 0;
        while (*p && *p != ':') { if (n < PATH_MAX - 2) t[n++] = *p; p++; }
        if (*p) p++;
        if (!n) t[n++] = '.';
        snprintf(t + n, sizeof t - n, "/%s", fichier);
        if (!access(t, X_OK)) return lance(pid, t, a, at, argv, envp, 0);
    }
    return ENOENT;
}
