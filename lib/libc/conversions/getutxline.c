struct utmpx *getutxline(const struct utmpx *q)
{
    struct utmpx c = *q;
    while (getutxent()) if ((ut.ut_type == LOGIN_PROCESS || ut.ut_type == USER_PROCESS) && !strncmp(ut.ut_line, c.ut_line, sizeof c.ut_line)) return &ut;
    return NULL;
}
