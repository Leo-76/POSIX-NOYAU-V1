int sigqueue(pid_t p, int s, const union sigval v)
{
    siginfo_t i; memset(&i, 0, sizeof i); i.si_value = v;
    return S3(sigqueue, p, s, &i);
}
