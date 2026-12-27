int ftrylockfile(FILE *f)
{
    if (proprio != pthread_self() && verrou_flux) return 1;
    prend_flux();
    return 0;
}
