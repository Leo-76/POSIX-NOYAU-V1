void pthread_exit(void *v)
{
    struct __fil *m = MOI;
    m->etat_annul = PTHREAD_CANCEL_DISABLE; m->retour = v;
    while (m->nettoyage) { struct __nettoyage *n = m->nettoyage; m->nettoyage = n->suiv; n->f(n->arg); }
    for (int tour = 0, encore = 1; tour < 4 && encore; tour++) {
        encore = 0;
        for (int i = 0; i < NCLES; i++) if (cles[i].prise && cles[i].fin && m->valeurs[i]) {
            void *x = m->valeurs[i]; m->valeurs[i] = NULL; encore = 1; cles[i].fin(x);
        }
    }
    __verrou(&liste);
    int dernier = --nb_fils == 0;
    m->fini = 1;
    __deverrou(&liste);
    if (dernier) exit(0);
    sigset_t tout = ~0UL;
    __brut(SYS_sigprocmask, SIG_BLOCK, (long)&tout, 0);
    for (;;) __brut(SYS_fil_fin, (long)&m->tid, 0, 0);
}
