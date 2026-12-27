static struct pipe *pipe_alloue(void)
{
    for (int i = 0; i < NFILE / 2; i++) if (!pipes[i].utilise) {
        struct pipe *p = &pipes[i];
        memset(p, 0, sizeof *p);
        if (!(p->buf = page_alloc())) return NULL;
        p->utilise = 1;
        return p;
    }
    return NULL;
}
static void pipe_libere(struct pipe *p) { page_free(p->buf); p->utilise = 0; }

struct file *fd_get(int fd) { return fd < 0 || fd >= OPEN_MAX ? NULL : cur->fd[fd]; }
