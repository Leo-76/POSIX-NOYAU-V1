/* ---------- chaines et nombres ---------- */
char *strtok_r(char *s, const char *sep, char **reste)
{
    if (!s && !(s = *reste)) return NULL;
    s += strspn(s, sep);
    if (!*s) { *reste = NULL; return NULL; }
    char *f = s + strcspn(s, sep);
    if (*f) *f++ = 0; else f = NULL;
    *reste = f;
    return s;
}
