int getrusage(int qui, struct rusage *u)
{
    struct tms t;
    if (qui != RUSAGE_SELF && qui != RUSAGE_CHILDREN) EN_ERREUR(EINVAL);
    times(&t);
    clock_t a = qui ? t.tms_cutime : t.tms_utime, s = qui ? t.tms_cstime : t.tms_stime;
    u->ru_utime = (struct timeval){ a / CLK_TCK, a % CLK_TCK * (1000000 / CLK_TCK) };
    u->ru_stime = (struct timeval){ s / CLK_TCK, s % CLK_TCK * (1000000 / CLK_TCK) };
    return 0;
}
