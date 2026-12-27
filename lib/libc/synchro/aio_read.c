int aio_read(struct aiocb *c) { return demande(c, OP_LIRE, NULL); }
