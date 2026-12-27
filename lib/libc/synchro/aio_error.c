int aio_error(const struct aiocb *c) { if (c->__magie != AIO_MAGIE) EN_ERREUR(EINVAL); return c->__erreur; }
