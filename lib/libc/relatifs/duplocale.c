locale_t duplocale(locale_t l)
{
    locale_t n = malloc(sizeof *n);
    if (!n) { errno = ENOMEM; return n; }
    *n = l == LC_GLOBAL_LOCALE ? locale_globale : *l;
    return n;
}
