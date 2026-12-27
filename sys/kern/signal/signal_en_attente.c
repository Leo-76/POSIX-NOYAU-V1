int signal_en_attente(struct fil *f) { return ((f->pending | f->p->pending) & ~f->bloques) != 0; }
