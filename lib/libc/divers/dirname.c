char *dirname(char *p)
{
    if (!p || !*p) return point;
    size_t n = strlen(p);
    while (n > 1 && p[n - 1] == '/') p[--n] = 0;
    char *b = strrchr(p, '/');
    if (!b) return point;
    while (b > p && *b == '/') b--;
    b[1] = 0;
    return p;
}
