int posix_spawn(pid_t *pid, const char *chemin, const posix_spawn_file_actions_t *a, const posix_spawnattr_t *at, char *const argv[], char *const envp[])
{
    return lance(pid, chemin, a, at, argv, envp, 0);
}
