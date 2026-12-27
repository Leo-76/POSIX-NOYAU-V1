static int ajoute(posix_spawn_file_actions_t *a, struct __action x)
{
    if (a->n == a->cap) {
        int cap = a->cap * 2 + 4;
        struct __action *v = realloc(a->v, cap * sizeof *v);
        if (!v) { free(x.chemin); return ENOMEM; }
        a->v = v; a->cap = cap;
    }
    a->v[a->n++] = x;
    return 0;
}
static int correct(int fd) { return fd >= 0 && fd < OUVERTS; }
int posix_spawn_file_actions_addopen(posix_spawn_file_actions_t *a, int fd, const char *chemin, int drapeaux, mode_t mode)
{
    if (!correct(fd)) return EBADF;
    char *c = strdup(chemin);
    if (!c) return ENOMEM;
    return ajoute(a, (struct __action){ A_OUVRE, fd, -1, drapeaux, mode, c });
}
