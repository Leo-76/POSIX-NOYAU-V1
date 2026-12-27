/* ---------- once et fork ---------- */
static void once_abandon(void *o) { __atomic_store_n((u32 *)o, 0, __ATOMIC_SEQ_CST); reveille(o, 128); }
int pthread_once(pthread_once_t *o, void (*f)(void))
{
    for (;;) {
        u32 c = echange_si(o, 0, 1);
        if (c == 2) return 0;
        if (!c) break;
        __futex(o, FUTEX_WAIT, 1, NULL);
    }
    pthread_cleanup_push(once_abandon, o);
    f();
    pthread_cleanup_pop(0);
    __atomic_store_n(o, 2, __ATOMIC_SEQ_CST);
    reveille(o, 128);
    return 0;
}
