static void depart(struct __fil *f)
{
    if (f->explicite) { struct sched_param p = { f->prio }; pthread_setschedparam((pthread_t)f, f->politique, &p); }
    __brut(SYS_sigprocmask, SIG_SETMASK, (long)&f->masque, 0);
    pthread_exit(f->depart(f->arg));
}

/* annulation : un signal reserve interrompt le fil vise */
static void annulation(int s)
{
    struct __fil *m = MOI;
    if (m->annule && m->etat_annul == PTHREAD_CANCEL_ENABLE && (m->type_annul == PTHREAD_CANCEL_ASYNCHRONOUS || m->dans_point))
        pthread_exit(PTHREAD_CANCELED);
}
void __point_annulation(void)
{
    struct __fil *m = MOI;
    if (m->annule && m->etat_annul == PTHREAD_CANCEL_ENABLE) pthread_exit(PTHREAD_CANCELED);
}
