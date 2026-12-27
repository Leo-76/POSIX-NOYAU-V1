/* ---------- attributs et creation ---------- */
#define PILE_DEFAUT (128 * 1024)
int pthread_attr_init(pthread_attr_t *a)
{
    *a = (pthread_attr_t){ 0, PTHREAD_INHERIT_SCHED, SCHED_OTHER, { 0 }, PILE_DEFAUT, PAGE_TAILLE, NULL, 1 };
    return 0;
}
