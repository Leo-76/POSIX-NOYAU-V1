int aio_write(struct aiocb *c) { return demande(c, OP_ECRIRE, NULL); }
