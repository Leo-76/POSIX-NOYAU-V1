static int est_processus(int t) { return t >= INIT_PROCESS && t <= DEAD_PROCESS; }
struct utmpx *getutxid(const struct utmpx *q)
{
    struct utmpx c = *q;
    while (getutxent())
        if (est_processus(c.ut_type) ? est_processus(ut.ut_type) && !memcmp(ut.ut_id, c.ut_id, sizeof c.ut_id) : ut.ut_type == c.ut_type) return &ut;
    return NULL;
}
