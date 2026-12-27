static int (*const classes[])(wint_t) = { iswalnum, iswalpha, iswblank, iswcntrl, iswdigit, iswgraph, iswlower, iswprint, iswpunct, iswspace, iswupper, iswxdigit };
wctype_t wctype(const char *n)
{
    static const char *const noms[] = { "alnum", "alpha", "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper", "xdigit" };
    for (int i = 0; i < 12; i++) if (!strcmp(n, noms[i])) return i + 1;
    return 0;
}
