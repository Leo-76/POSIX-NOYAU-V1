static int connu(struct __fil *f)
{
    for (int i = 0; i < 128; i++) if (vivants[i] == f && f) return 1;
    return 0;
}
static void oublie(struct __fil *f) { for (int i = 0; i < 128; i++) if (vivants[i] == f) vivants[i] = NULL; }
static void rend(struct __fil *f) { if (f->projection) munmap(f->projection, f->taille); }
/* les fils detaches termines rendent leur pile au prochain pthread_create */
static void ramasse(void)
{
    for (int i = 0; i < 128; i++) {
        struct __fil *f = vivants[i];
        if (f && f->fini && f->detache && !f->tid) { vivants[i] = NULL; rend(f); }
    }
}

/* cles de donnees propres a chaque fil */
static struct { int prise; void (*fin)(void *); } cles[NCLES];
int pthread_key_create(pthread_key_t *k, void (*fin)(void *))
{
    for (int i = 0; i < NCLES; i++) if (!cles[i].prise) {
        cles[i].prise = 1; cles[i].fin = fin; *k = i;
        for (int j = 0; j < 128; j++) if (vivants[j]) vivants[j]->valeurs[i] = NULL;
        return 0;
    }
    return EAGAIN;
}
