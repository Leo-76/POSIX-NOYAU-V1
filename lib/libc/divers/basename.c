/* ---------- libgen ---------- */
static char point[] = ".";
char *basename(char *p)
{
    if (!p || !*p) return point;
    size_t n = strlen(p);
    while (n > 1 && p[n - 1] == '/') p[--n] = 0;
    char *b = strrchr(p, '/');
    return b && b[1] ? b + 1 : p;
}
