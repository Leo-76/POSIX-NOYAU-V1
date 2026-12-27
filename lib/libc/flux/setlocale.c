char *setlocale(int c, const char *l)
{
    if (c < LC_ALL || c > LC_MESSAGES) return NULL;
    return !l || !*l || !strcmp(l, "C") || !strcmp(l, "POSIX") ? "C" : NULL;
}
