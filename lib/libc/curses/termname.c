char *termname(void)
{
    static char b[15];
    const char *t = getenv("TERM");
    snprintf(b, sizeof b, "%s", t && *t ? t : "noyau");
    return b;
}
