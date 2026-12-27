char *fgets(char *d, int n, FILE *f)
{
    int i = 0, c = 0;
    while (i < n - 1 && (c = octet(f)) != EOF) { d[i++] = (char)c; if (c == '\n') break; }
    if (!i && c == EOF) return NULL;
    d[i] = 0;
    return d;
}
