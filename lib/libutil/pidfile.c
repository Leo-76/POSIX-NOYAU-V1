/* Le verrou est un verrou fcntl : il appartient au processus et n'est pas herite par fork.
   pidfile_write le reprend donc dans le processus qui ecrit (apres daemon(), par exemple). */
#include <libutil.h>

struct pidfh { int fd; u64 dev; ino_t ino; char chemin[PATH_MAX]; };

static int verrouille(int fd)
{
    struct flock v = { .l_type = F_WRLCK, .l_whence = SEEK_SET };
    return fcntl(fd, F_SETLK, &v);
}
/* le fichier ouvert est-il encore celui que designe le chemin ? */
static int en_place(int fd, const char *chemin)
{
    struct stat a, b;
    return !fstat(fd, &a) && !stat(chemin, &b) && a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}
static int a_nous(const struct pidfh *p)
{
    struct stat s;
    if (p && !fstat(p->fd, &s) && s.st_dev == p->dev && s.st_ino == p->ino) return 1;
    errno = EINVAL;
    return 0;
}
static void abandonne(struct pidfh *p, int code)
{
    if (p->fd >= 0) close(p->fd);
    free(p);
    errno = code;
}

struct pidfh *pidfile_open(const char *chemin, mode_t mode, pid_t *autre)
{
    struct pidfh *p = malloc(sizeof *p);
    if (!p) return NULL;
    p->fd = -1;
    int n = chemin ? snprintf(p->chemin, sizeof p->chemin, "%s", chemin)
        : snprintf(p->chemin, sizeof p->chemin, "/var/run/%s.pid",
                   strrchr(__nom_prog, '/') ? strrchr(__nom_prog, '/') + 1 : __nom_prog);
    if (n >= (int)sizeof p->chemin) { abandonne(p, ENAMETOOLONG); return NULL; }
    for (;;) {
        p->fd = open(p->chemin, O_RDWR | O_CREAT | O_CLOEXEC, mode);
        if (p->fd < 0) { abandonne(p, errno); return NULL; }
        if (verrouille(p->fd)) {
            int code = errno;
            if (code == EAGAIN || code == EACCES) {
                char t[24];
                ssize_t r = read(p->fd, t, sizeof t - 1);
                t[r > 0 ? r : 0] = 0;
                if (autre) *autre = r > 0 ? atoi(t) : -1;
                code = EEXIST;
            }
            abandonne(p, code);
            return NULL;
        }
        if (en_place(p->fd, p->chemin)) break;
        close(p->fd);                        /* retire entre l'ouverture et le verrou */
    }
    struct stat s;
    if (fstat(p->fd, &s) || ftruncate(p->fd, 0)) { abandonne(p, errno); return NULL; }
    p->dev = s.st_dev;
    p->ino = s.st_ino;
    return p;
}

int pidfile_write(struct pidfh *p)
{
    char t[24];
    if (!a_nous(p) || verrouille(p->fd)) return -1;
    int n = snprintf(t, sizeof t, "%d", (int)getpid());
    if (ftruncate(p->fd, 0) || pwrite(p->fd, t, n, 0) != n) return -1;
    return 0;
}

int pidfile_close(struct pidfh *p)
{
    if (!a_nous(p)) return -1;
    int r = close(p->fd);
    free(p);
    return r;
}

int pidfile_remove(struct pidfh *p)
{
    if (!a_nous(p)) return -1;
    int r = en_place(p->fd, p->chemin) ? unlink(p->chemin) : 0;
    int code = errno;
    if (close(p->fd) && !r) r = -1, code = errno;
    free(p);
    errno = code;
    return r;
}

int pidfile_fileno(const struct pidfh *p)
{
    return a_nous(p) ? p->fd : -1;
}
