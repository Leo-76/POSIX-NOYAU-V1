unsigned long strtoul(const char *s, char **fin, int base)
{
    int neg, trop;
    unsigned long v = lit_entier(s, fin, base, &neg, &trop);
    if (trop) { errno = ERANGE; return ~0UL; }
    return neg ? 0 - v : v;
}
