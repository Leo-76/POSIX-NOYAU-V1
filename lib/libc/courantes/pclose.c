int pclose(FILE *f)
{
    struct tuyau **u = &tuyaux, *t;
    while (*u && (*u)->f != f) u = &(*u)->suivant;
    if (!(t = *u)) { errno = EINVAL; return -1; }
    *u = t->suivant;
    fclose(f);
    int st;
    pid_t r;
    while ((r = waitpid(t->p, &st, 0)) < 0 && errno == EINTR) { }
    free(t);
    return r < 0 ? -1 : st;
}
