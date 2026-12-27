int posix_spawn_file_actions_addchdir(posix_spawn_file_actions_t *a, const char *chemin)
{
    char *c = strdup(chemin);
    return c ? ajoute(a, (struct __action){ A_VA, -1, -1, 0, 0, c }) : ENOMEM;
}
