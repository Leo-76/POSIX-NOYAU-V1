int posix_spawn_file_actions_addclose(posix_spawn_file_actions_t *a, int fd)
{
    return correct(fd) ? ajoute(a, (struct __action){ A_FERME, fd, -1, 0, 0, NULL }) : EBADF;
}
