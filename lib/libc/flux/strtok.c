char *strtok(char *s, const char *e)
{
    static char *suite;
    if (!s) s = suite;
    if (!s) return NULL;
    s += strspn(s, e);
    if (!*s) { suite = NULL; return NULL; }
    char *f = s + strcspn(s, e);
    suite = *f ? f + 1 : NULL;
    *f = 0;
    return s;
}
