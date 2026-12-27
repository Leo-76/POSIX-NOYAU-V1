size_t wcrtomb(char *s, wchar_t w, mbstate_t *e)
{
    (void)e;
    if (!s) return 1;
    if ((unsigned)w > 255) { errno = EILSEQ; return (size_t)-1; }
    *s = (char)w;
    return 1;
}
