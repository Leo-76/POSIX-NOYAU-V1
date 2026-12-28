#define MATTR(nom, champ, bon) \
    int pthread_mutexattr_set##nom(pthread_mutexattr_t *a, int v) { if (!a->initialise || !(bon)) return EINVAL; a->champ = v; return 0; } \
    int pthread_mutexattr_get##nom(const pthread_mutexattr_t *a, int *v) { if (!a->initialise) return EINVAL; *v = a->champ; return 0; }
MATTR(type, type, v >= 0 && v <= 2)
MATTR(pshared, pshared, v == 0 || v == 1)
MATTR(protocol, protocole, v >= 0 && v <= 2)
MATTR(prioceiling, plafond, v >= 1 && v <= 99)
MATTR(robust, robuste, v == PTHREAD_MUTEX_STALLED || v == PTHREAD_MUTEX_ROBUST)
int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)
{
    if (a && !a->initialise) return EINVAL;
    *m = (pthread_mutex_t){ 0, a ? a->type : 0, a ? a->pshared : 0, a ? a->protocole : 0, a ? a->plafond : 99, 0, 0 };   /* plafond par defaut : la plus haute priorite */
    m->robuste = a ? a->robuste : 0;
    return 0;
}
int pthread_mutex_destroy(pthread_mutex_t *m) { if (m->mot) return EBUSY; m->type = -1; return 0; }
