#define OUVERTS 32                              /* descripteurs par processus dans ce noyau */
enum { A_OUVRE, A_FERME, A_DOUBLE, A_VA, A_FVA };
struct __action { int quoi, fd, de, drapeaux; mode_t mode; char *chemin; };

int posix_spawn_file_actions_init(posix_spawn_file_actions_t *a) { a->v = NULL; a->n = a->cap = 0; return 0; }
