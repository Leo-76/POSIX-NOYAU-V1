int timer_settime(timer_t t, int f, const struct itimerspec *v, struct itimerspec *a)
{
    return S3(timer_settime, (unsigned)t | (long)f << 32, v, a);
}
