wchar_t *fgetws(wchar_t *d, int n, FILE *f)
{
    int i = 0, c = 0;
    while (i < n - 1 && (c = fgetc(f)) != EOF) { d[i++] = c; if (c == '\n') break; }
    if (!i && c == EOF) return NULL;
    d[i] = 0;
    return d;
}
