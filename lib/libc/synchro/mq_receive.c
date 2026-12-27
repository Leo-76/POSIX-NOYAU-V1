ssize_t mq_receive(mqd_t q, char *m, size_t n, unsigned *prio) { return mq_timedreceive(q, m, n, prio, NULL); }
