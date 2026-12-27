int getlogin_r(char *d, size_t n)
{
    const char *l = getlogin();
    if (!l) return ENXIO;
    if (strlen(l) >= n) return ERANGE;
    strcpy(d, l);
    return 0;
}
