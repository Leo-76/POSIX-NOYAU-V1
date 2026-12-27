size_t confstr(int nom, char *d, size_t n)
{
    if (nom != _CS_PATH) { errno = EINVAL; return 0; }
    if (d && n) snprintf(d, n, "%s", "/bin");
    return sizeof "/bin";
}
