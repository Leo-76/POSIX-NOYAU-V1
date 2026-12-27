int sigaction(int s, const struct sigaction *a, struct sigaction *o)
{
    struct sigaction c;
    if (a) { c = *a; c.sa_restorer = __retour_signal; c.sa_flags |= SA_RESTORER; a = &c; }
    return S3(sigaction, s, a, o);
}
