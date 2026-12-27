int mq_send(mqd_t q, const char *m, size_t n, unsigned prio) { return mq_timedsend(q, m, n, prio, NULL); }
