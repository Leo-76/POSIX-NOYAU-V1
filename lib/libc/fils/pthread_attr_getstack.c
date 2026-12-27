#define ATTR(nom, champ, type, bon) \
    int pthread_attr_set##nom(pthread_attr_t *a, type v) { if (!(bon)) return EINVAL; a->champ = v; return 0; } \
    int pthread_attr_get##nom(const pthread_attr_t *a, type *v) { *v = a->champ; return 0; }
ATTR(detachstate, detache, int, v == 0 || v == 1)
ATTR(stacksize, pile_taille, size_t, v >= PTHREAD_STACK_MIN && v <= 0x1000000)
ATTR(guardsize, garde, size_t, v <= 0x100000)
ATTR(inheritsched, herite, int, v == 0 || v == 1)
ATTR(schedpolicy, politique, int, v >= SCHED_OTHER && v <= SCHED_RR)
ATTR(stackaddr, pile, void *, 1)
int pthread_attr_setstack(pthread_attr_t *a, void *p, size_t n)
{
    if (n < PTHREAD_STACK_MIN) return EINVAL;
    a->pile = p; a->pile_taille = n;
    return 0;
}
int pthread_attr_getstack(const pthread_attr_t *a, void **p, size_t *n) { *p = a->pile; *n = a->pile_taille; return 0; }
