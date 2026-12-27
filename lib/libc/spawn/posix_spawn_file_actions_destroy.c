int posix_spawn_file_actions_destroy(posix_spawn_file_actions_t *a)
{
    for (int i = 0; i < a->n; i++) free(a->v[i].chemin);
    free(a->v);
    return posix_spawn_file_actions_init(a);
}
