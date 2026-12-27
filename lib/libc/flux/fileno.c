int fileno(FILE *f) { if (f->m) errno = EBADF; return f->fd; }
