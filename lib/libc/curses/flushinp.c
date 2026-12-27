int flushinp(void) { E->n_attente = 0; tcflush(E->e, TCIFLUSH); return OK; }
