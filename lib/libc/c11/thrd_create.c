/* ---------- ordre des octets ---------- */
#define ORDRE(n) uint##n##_t htobe##n(uint##n##_t v) { return __builtin_bswap##n(v); } uint##n##_t be##n##toh(uint##n##_t v) { return __builtin_bswap##n(v); } \
    uint##n##_t htole##n(uint##n##_t v) { return v; } uint##n##_t le##n##toh(uint##n##_t v) { return v; }
ORDRE(16) ORDRE(32) ORDRE(64)

/* ---------- threads.h ---------- */
static int c11(int e) { return !e ? thrd_success : e == EBUSY ? thrd_busy : e == ENOMEM || e == EAGAIN ? thrd_nomem : e == ETIMEDOUT ? thrd_timedout : thrd_error; }
struct depart { thrd_start_t f; void *a; };
static void *lance(void *p)
{
    struct depart d = *(struct depart *)p;
    free(p);
    return (void *)(long)d.f(d.a);
}
int thrd_create(thrd_t *t, thrd_start_t f, void *a)
{
    struct depart *d = malloc(sizeof *d);
    if (!d) return thrd_nomem;
    d->f = f; d->a = a;
    int e = pthread_create(t, NULL, lance, d);
    if (e) free(d);
    return c11(e);
}
