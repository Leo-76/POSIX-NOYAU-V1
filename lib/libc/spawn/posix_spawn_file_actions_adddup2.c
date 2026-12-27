int posix_spawn_file_actions_adddup2(posix_spawn_file_actions_t *a, int de, int vers)
{
    return correct(de) && correct(vers) ? ajoute(a, (struct __action){ A_DOUBLE, vers, de, 0, 0, NULL }) : EBADF;
}
