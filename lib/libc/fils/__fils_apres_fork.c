/* dans le fils d'un fork il ne reste qu'un fil */
void __fils_apres_fork(void)
{
    struct __fil *m = MOI;
    m->tid = (int)__brut(SYS_gettid, 0, 0, 0);
    memset(vivants, 0, sizeof vivants); vivants[0] = m; nb_fils = 1; liste = 0;
}
