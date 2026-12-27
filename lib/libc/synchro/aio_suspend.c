int aio_suspend(const struct aiocb *const l[], int n, const struct timespec *delai)
{
    struct timespec fin, r;
    if (delai) {
        clock_gettime(CLOCK_MONOTONIC, &fin);
        fin.tv_sec += delai->tv_sec; fin.tv_nsec += delai->tv_nsec;
        if (fin.tv_nsec >= 1000000000) fin.tv_sec++, fin.tv_nsec -= 1000000000;
    }
    __point_annulation();
    for (;;) {
        u32 vu = __atomic_load_n(&achevees, __ATOMIC_SEQ_CST);
        for (int i = 0; i < n; i++) if (l[i] && l[i]->__erreur != EINPROGRESS) return 0;
        if (delai && !__reste(CLOCK_MONOTONIC, &fin, &r)) EN_ERREUR(EAGAIN);
        __entre_point();
        int e = __futex(&achevees, FUTEX_WAIT, vu, delai ? &r : NULL);
        __sort_point();
        if (e == -EINTR) EN_ERREUR(EINTR);
    }
}
