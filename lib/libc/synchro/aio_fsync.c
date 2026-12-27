int aio_fsync(int op, struct aiocb *c)
{
    if (op != O_SYNC && op != O_DSYNC) EN_ERREUR(EINVAL);
    return demande(c, OP_SYNC, NULL);
}
