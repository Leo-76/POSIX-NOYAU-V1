int timer_create(clockid_t h, struct sigevent *e, timer_t *t) { return S3(timer_create, h, e, t); }
